.. _ug_crypto_supported_features:

Supported cryptographic operations in the |NCS|
###############################################

.. contents::
   :local:
   :depth: 2

This reference page lists the supported features and limitations of cryptographic operations in the |NCS|.

.. note::
   Cryptographic features and algorithms that are not listed on this page are not supported by Oberon PSA Crypto in the |NCS|.
   Similarly, if a driver is not available for a device Series for a given feature, it is not included in the corresponding section.

Support definitions
*******************

This page uses the same definitions as the :ref:`software_maturity` page, with the exception of not listing features that are not supported.

.. include:: ../../releases_and_maturity/software_maturity.rst
    :start-after: software_maturity_definitions_start
    :end-before: software_maturity_definitions_end

.. _ug_crypto_supported_features_hardware:

Hardware support for PSA Crypto implementations
***********************************************

The following tables list hardware support for the PSA Crypto implementations in the |NCS|.

.. include:: ../../releases_and_maturity/software_maturity.rst
    :start-after: crypto_support_table_start
    :end-before: crypto_support_table_end

.. _ug_crypto_supported_features_operations:

Cryptographic feature support
*****************************

The following sections list the supported cryptographic features and algorithms.
The lists are organized by device Series and cryptographic drivers: :ref:`nrf_cc3xx <crypto_drivers_cc3xx>`, :ref:`CRACEN <crypto_drivers_cracen>`, and :ref:`nrf_oberon <crypto_drivers_oberon>`.

The listed ``CONFIG_`` Kconfig options enable the features and algorithms for the drivers that support them.
The Kconfig options follow the ``CONFIG_PSA_WANT_*`` + ``CONFIG_PSA_USE_*`` configuration scheme, which is described in detail on the :ref:`crypto_drivers` page.
When you select Kconfig options for the wanted features and drivers to use, the corresponding Oberon PSA Crypto directives are compiled into the build to make the optimal driver selection.
For more information, see the :ref:`nrf_security_drivers` page.

.. note::
   On the nRF54H20 and nRF9251 SoCs, the |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.
   The ``PSA_WANT_*`` and ``PSA_USE_*`` directives are directly implemented within |ISE|.
   Enabling any feature with the corresponding Kconfig options will have no effect.

.. _ug_crypto_supported_features_key_types:

Key types and key management
============================

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring key types that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the management of the supported key types.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   None of the drivers support deriving an RSA key pair from a key derivation operation.
   The :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE` Kconfig option is available, but enabling it does not add RSA key pair derivation support.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported key types for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key type support per device (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Configuration option
                 - nRF52840
               * - AES
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                 - Supported
               * - Chacha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                 - Supported
               * - ECC Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
               * - ECC Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
               * - ECC Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
               * - ECC Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
               * - ECC Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                 - Supported
               * - RSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
               * - RSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
               * - RSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - Supported
               * - RSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
               * - RSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                 - Supported
               * - XChaCha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                 - --
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                 - Supported
               * - HSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                 - --
               * - LMS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                 - --
               * - XMSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                 - --
               * - XMSS-MT Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                 - --
               * - ML-DSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                 - --
               * - ML-DSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                 - --
               * - ML-DSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                 - --
               * - ML-DSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                 - --
               * - ML-DSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                 - --
               * - ML-KEM Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                 - --
               * - ML-KEM Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                 - --
               * - ML-KEM Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                 - --
               * - ML-KEM Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                 - --
               * - ML-KEM Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                 - --
               * - WPA3-SAE PT key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                 - --
               * - ASCON
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Key type support per device (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - AES
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                 - Supported
                 - Supported
                 - Supported
               * - Chacha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
               * - ECC Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
               * - RSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
               * - RSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                 - Supported
                 - Supported
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                 - Supported
                 - Supported
                 - Supported
               * - HSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
               * - LMS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS-MT Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
               * - WPA3-SAE PT key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following tables list the supported key types for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key type support per device (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Configuration option
                 - nRF5340
               * - AES
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                 - Supported
               * - Chacha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                 - Supported
               * - ECC Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
               * - ECC Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
               * - ECC Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
               * - ECC Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
               * - ECC Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                 - Supported
               * - RSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
               * - RSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
               * - RSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - Supported
               * - RSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
               * - RSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                 - Supported
               * - XChaCha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                 - --
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                 - Supported
               * - HSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                 - --
               * - LMS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                 - --
               * - XMSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                 - --
               * - XMSS-MT Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                 - --
               * - ML-DSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                 - --
               * - ML-DSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                 - --
               * - ML-DSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                 - --
               * - ML-DSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                 - --
               * - ML-DSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                 - --
               * - ML-KEM Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                 - --
               * - ML-KEM Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                 - --
               * - ML-KEM Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                 - --
               * - ML-KEM Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                 - --
               * - ML-KEM Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                 - --
               * - WPA3-SAE PT key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                 - --
               * - ASCON
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Key type support per device (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Configuration option
                 - nRF5340
               * - AES
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                 - Supported
               * - Chacha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                 - Supported
               * - ECC Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
               * - ECC Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
               * - ECC Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
               * - ECC Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
               * - ECC Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                 - Supported
               * - RSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
               * - RSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
               * - RSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
               * - RSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
               * - RSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                 - Supported
               * - XChaCha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                 - Supported
               * - HSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                 - Experimental
               * - LMS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                 - Experimental
               * - XMSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                 - Experimental
               * - XMSS-MT Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                 - Experimental
               * - ML-DSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                 - Experimental
               * - ML-DSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                 - Experimental
               * - ML-DSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                 - Experimental
               * - ML-DSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                 - Experimental
               * - ML-DSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                 - Experimental
               * - ML-KEM Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                 - Experimental
               * - ML-KEM Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                 - Experimental
               * - ML-KEM Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                 - Experimental
               * - ML-KEM Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                 - Experimental
               * - ML-KEM Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                 - Experimental
               * - WPA3-SAE PT key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                 - Experimental
               * - ASCON
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                 - Experimental

   .. tab:: nRF54H Series

      The following tables list the supported key types for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Key type support per device (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Supported directive
                 - nRF54H20
               * - AES
                 - ``PSA_WANT_KEY_TYPE_AES``
                 - Supported
               * - Chacha20
                 - ``PSA_WANT_KEY_TYPE_CHACHA20``
                 - Supported
               * - ECC Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT``
                 - Supported
               * - ECC Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT``
                 - Supported
               * - ECC Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE``
                 - Supported
               * - ECC Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE``
                 - Supported
               * - ECC Public Key
                 - ``PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY``
                 - Supported
               * - RSA Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT``
                 - --
               * - RSA Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT``
                 - --
               * - RSA Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE``
                 - --
               * - RSA Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE``
                 - --
               * - RSA Public Key
                 - ``PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY``
                 - --
               * - XChaCha20
                 - ``PSA_WANT_KEY_TYPE_XCHACHA20``
                 - --
               * - HMAC
                 - ``PSA_WANT_KEY_TYPE_HMAC``
                 - --
               * - HSS Public Key
                 - ``PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY``
                 - --
               * - LMS Public Key
                 - ``PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY``
                 - --
               * - XMSS Public Key
                 - ``PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY``
                 - --
               * - XMSS-MT Public Key
                 - ``PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY``
                 - --
               * - ML-DSA Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT``
                 - --
               * - ML-DSA Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT``
                 - --
               * - ML-DSA Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE``
                 - --
               * - ML-DSA Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE``
                 - --
               * - ML-DSA Public Key
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY``
                 - --
               * - ML-KEM Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT``
                 - --
               * - ML-KEM Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT``
                 - --
               * - ML-KEM Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE``
                 - --
               * - ML-KEM Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE``
                 - --
               * - ML-KEM Public Key
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY``
                 - --
               * - WPA3-SAE key
                 - ``PSA_WANT_KEY_TYPE_WPA3_SAE``
                 - --


   .. tab:: nRF54L Series

      The following tables list the supported key types for nRF54L Series devices.

      .. note::
         Only some of these key types can be :ref:`stored in the Key Management Unit (KMU) <ug_kmu_guides_supported_key_types>`.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Key type support per device (CRACEN driver) - nRF54L Series
              :header-rows: 1
              :widths: auto

              * - Key type
                - Configuration option
                - nRF54L05
                - nRF54L10
                - nRF54L15
                - nRF54LC10A
                - nRF54LM20A
                - nRF54LM20B
                - nRF54LV10A
                - nRF54LS05A
                - nRF54LS05B
              * - AES
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - Chacha20
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - ECC Key Pair Import
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - ECC Key Pair Export
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - ECC Key Pair Generate
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - ECC Key Pair Derive
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - ECC Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - RSA Key Pair Import
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - RSA Key Pair Export
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - RSA Key Pair Generate
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - RSA Key Pair Derive
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
              * - RSA Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - XChaCha20
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
              * - HMAC
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                - Supported
                - Supported
                - Supported
                - Experimental
                - Supported
                - Supported
                - Supported
                - --
                - --
              * - HSS Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
              * - LMS Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
              * - XMSS Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
              * - XMSS-MT Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
              * - ML-DSA Key Pair Import
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-DSA Key Pair Export
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-DSA Key Pair Generate
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-DSA Key Pair Derive
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-DSA Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-KEM Key Pair Import
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-KEM Key Pair Export
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-KEM Key Pair Generate
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-KEM Key Pair Derive
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-KEM Public Key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - WPA3-SAE key
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ASCON
                - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --
                - --

            .. note::
               ML-DSA and ML-KEM key pair generate and derive operations are implemented in TF-PSA-Crypto (Oberon PSA Crypto), not in the CRACEN driver.

         .. tab:: nrf_oberon

            .. list-table:: Key type support per device (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - AES
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Chacha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - RSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - RSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - LMS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS-MT Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-DSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-DSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-DSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-DSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-KEM Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-KEM Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-KEM Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-KEM Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-KEM Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - WPA3-SAE PT key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF91 Series

      The following tables list the supported key types for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key type support per device (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - AES
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - Chacha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - ECC Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
               * - RSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                 - --
                 - --
                 - --
                 - --
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                 - --
                 - --
                 - --
                 - --
               * - LMS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                 - --
                 - --
                 - --
                 - --
               * - XMSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                 - --
                 - --
                 - --
                 - --
               * - XMSS-MT Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                 - --
                 - --
                 - --
                 - --
               * - ML-KEM Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                 - --
                 - --
                 - --
                 - --
               * - ML-KEM Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                 - --
                 - --
                 - --
                 - --
               * - ML-KEM Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
               * - ML-KEM Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
               * - ML-KEM Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                 - --
                 - --
                 - --
                 - --
               * - WPA3-SAE key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                 - --
                 - --
                 - --
                 - --
               * - ASCON
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Key type support per device (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - AES
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Chacha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECC Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
               * - RSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
               * - RSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - LMS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS-MT Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Key Pair Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM Public Key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - WPA3-SAE key
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF92 Series

      The following tables list the supported key types for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Key type support per device (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - Key type
                 - Supported directive
                 - nRF9251
               * - AES
                 - ``PSA_WANT_KEY_TYPE_AES``
                 - Supported
               * - Chacha20
                 - ``PSA_WANT_KEY_TYPE_CHACHA20``
                 - Supported
               * - ECC Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT``
                 - Supported
               * - ECC Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT``
                 - Supported
               * - ECC Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE``
                 - Supported
               * - ECC Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE``
                 - Supported
               * - ECC Public Key
                 - ``PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY``
                 - Supported
               * - RSA Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT``
                 - Supported
               * - RSA Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT``
                 - Supported
               * - RSA Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE``
                 - Supported
               * - RSA Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE``
                 - --
               * - RSA Public Key
                 - ``PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY``
                 - Supported
               * - XChaCha20
                 - ``PSA_WANT_KEY_TYPE_XCHACHA20``
                 - --
               * - HMAC
                 - ``PSA_WANT_KEY_TYPE_HMAC``
                 - Supported
               * - HSS Public Key
                 - ``PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY``
                 - --
               * - LMS Public Key
                 - ``PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY``
                 - --
               * - XMSS Public Key
                 - ``PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY``
                 - --
               * - XMSS-MT Public Key
                 - ``PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY``
                 - --
               * - ML-DSA Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT``
                 - --
               * - ML-DSA Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT``
                 - --
               * - ML-DSA Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE``
                 - --
               * - ML-DSA Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE``
                 - --
               * - ML-DSA Public Key
                 - ``PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY``
                 - --
               * - ML-KEM Key Pair Import
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT``
                 - --
               * - ML-KEM Key Pair Export
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT``
                 - --
               * - ML-KEM Key Pair Generate
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE``
                 - --
               * - ML-KEM Key Pair Derive
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE``
                 - --
               * - ML-KEM Public Key
                 - ``PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY``
                 - --
               * - WPA3-SAE key
                 - ``PSA_WANT_KEY_TYPE_WPA3_SAE``
                 - --

Key management
--------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the management of the supported key types (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the key management support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key management support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`

         .. tab:: nrf_oberon

            .. list-table:: Key management support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - Configuration automatically generated based on the enabled key types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`

   .. tab:: nRF53 Series

      The following tables list the key management support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key management support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`

         .. tab:: nrf_oberon

            .. list-table:: Key management support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - Configuration automatically generated based on the enabled key types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`

   .. tab:: nRF54L Series

      The following tables list the key management support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Key management support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`

         .. tab:: nrf_oberon

            .. list-table:: Key management support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - Configuration automatically generated based on the enabled key types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`

   .. tab:: nRF91 Series

      The following tables list the key management support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key management support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`

         .. tab:: nrf_oberon

            .. list-table:: Key management support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key types
               * - Configuration automatically generated based on the enabled key types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_AES`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_CHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XCHACHA20`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_HSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_LMS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_XMSS_MT_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_DSA_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                   | :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_IMPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_EXPORT`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_GENERATE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_KEY_PAIR_DERIVE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ML_KEM_PUBLIC_KEY`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_WPA3_SAE`
                   | :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ASCON`

.. _ug_crypto_supported_features_cipher_modes:

Cipher modes
============

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring cipher modes that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate cipher driver for the supported cipher modes.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   Key size configuration is supported as described in `AES key size configuration`_, for all algorithms except the stream cipher.

   The :ref:`nrf_security_drivers_cc3xx` is limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported cipher modes for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Cipher mode support per device (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF52840
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Supported
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Supported
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Supported
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Supported
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - --
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: Cipher mode support per device (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Supported
                 - Supported
                 - Supported
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Supported
                 - Supported
                 - Supported
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - Supported
                 - Supported
                 - Supported
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following tables list the supported cipher modes for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Cipher mode support per device (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF5340
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Supported
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Supported
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Supported
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Supported
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - --
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: Cipher mode support per device (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF5340
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Supported
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Supported
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Supported
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Supported
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - Supported
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Supported

   .. tab:: nRF54H Series

      The following tables list the supported cipher modes for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Cipher mode support per device (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Supported directive
                 - nRF54H20
               * - ECB no padding
                 - ``PSA_WANT_ALG_ECB_NO_PADDING``
                 - Supported
               * - CBC no padding
                 - ``PSA_WANT_ALG_CBC_NO_PADDING``
                 - Supported
               * - CBC PKCS#7 padding
                 - ``PSA_WANT_ALG_CBC_PKCS7``
                 - Supported
               * - CTR
                 - ``PSA_WANT_ALG_CTR``
                 - Supported
               * - CCM* no tag
                 - ``PSA_WANT_ALG_CCM_STAR_NO_TAG``
                 - --
               * - Stream cipher
                 - ``PSA_WANT_ALG_STREAM_CIPHER``
                 - --


   .. tab:: nRF54L Series

      The following tables list the supported cipher modes for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Cipher mode support per device (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

            .. note::

               192-bit keys are not supported for nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A when using the CRACEN driver.
               See also :ref:`ug_crypto_supported_features_aes_key_sizes`.

         .. tab:: nrf_oberon

            .. list-table:: Cipher mode support per device (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following tables list the supported cipher modes for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Cipher mode support per device (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - --
                 - --
                 - --
                 - --
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: Cipher mode support per device (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - ECB no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CBC no padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CBC PKCS#7 padding
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CTR
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CCM* no tag
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Stream cipher
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following tables list the supported cipher modes for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Cipher mode support per device (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - Cipher mode
                 - Supported directive
                 - nRF9251
               * - ECB no padding
                 - ``PSA_WANT_ALG_ECB_NO_PADDING``
                 - Supported
               * - CBC no padding
                 - ``PSA_WANT_ALG_CBC_NO_PADDING``
                 - Supported
               * - CBC PKCS#7 padding
                 - ``PSA_WANT_ALG_CBC_PKCS7``
                 - Supported
               * - CTR
                 - ``PSA_WANT_ALG_CTR``
                 - Supported
               * - CCM* no tag
                 - ``PSA_WANT_ALG_CCM_STAR_NO_TAG``
                 - --
               * - Stream cipher
                 - ``PSA_WANT_ALG_STREAM_CIPHER``
                 - --

Cipher driver
-------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported cipher modes (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the cipher driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Cipher driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_CIPHER_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

         .. tab:: nrf_oberon

            .. list-table:: Cipher driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - Configuration automatically generated based on the enabled cipher modes. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

   .. tab:: nRF53 Series

      The following tables list the cipher driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Cipher driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_CIPHER_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

         .. tab:: nrf_oberon

            .. list-table:: Cipher driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - Configuration automatically generated based on the enabled cipher modes. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

   .. tab:: nRF54L Series

      The following tables list the cipher driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Cipher driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_CIPHER_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

         .. tab:: nrf_oberon

            .. list-table:: Cipher driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - Configuration automatically generated based on the enabled cipher modes. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

   .. tab:: nRF91 Series

      The following tables list the cipher driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Cipher driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_CIPHER_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

         .. tab:: nrf_oberon

            .. list-table:: Cipher driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported cipher modes
               * - Configuration automatically generated based on the enabled cipher modes. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECB_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_NO_PADDING`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CBC_PKCS7`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM_STAR_NO_TAG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_STREAM_CIPHER`

.. _ug_crypto_supported_features_key_agreement_algorithms:

Key agreement algorithms
========================

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring key agreement algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported key agreement algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   The algorithm support when using ECC key types is dependent on one or more Kconfig options enabling curve support according to `ECC curve types`_.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported key agreement algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key agreement algorithm support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF52840
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: Key agreement algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following tables list the supported key agreement algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key agreement algorithm support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF5340
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: Key agreement algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF5340
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Supported

   .. tab:: nRF54H Series

      The following tables list the supported key agreement algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Key agreement algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Supported directive
                 - nRF54H20
               * - ECDH
                 - ``PSA_WANT_ALG_ECDH``
                 - Supported

   .. tab:: nRF54L Series

      The following tables list the supported key agreement algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Key agreement algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Key agreement algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following tables list the supported key agreement algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key agreement algorithm support per device (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Experimental
                 - Supported
                 - Supported
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: Key agreement algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - ECDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following tables list the supported key agreement algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Key agreement algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - Key agreement algorithm
                 - Supported directive
                 - nRF9251
               * - ECDH
                 - ``PSA_WANT_ALG_ECDH``
                 - Supported

Key agreement driver
--------------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported key agreement algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the key agreement driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key agreement driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_AGREEMENT_DRIVER`
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`

         .. tab:: nrf_oberon

            .. list-table:: Key agreement driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - Configuration automatically generated based on the enabled key agreement algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH` (limited to curve types secp224r1, secp256r1, secp384r1, and Curve25519)

   .. tab:: nRF53 Series

      The following tables list the key agreement driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key agreement driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_AGREEMENT_DRIVER`
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`

         .. tab:: nrf_oberon

            .. list-table:: Key agreement driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - Configuration automatically generated based on the enabled key agreement algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH` (limited to curve types secp224r1, secp256r1, secp384r1, and Curve25519)

   .. tab:: nRF54L Series

      The following tables list the key agreement driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Key agreement driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_KEY_AGREEMENT_DRIVER`
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`

         .. tab:: nrf_oberon

            .. list-table:: Key agreement driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - Configuration automatically generated based on the enabled key agreement algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH` (limited to curve types secp224r1, secp256r1, secp384r1, and Curve25519)

   .. tab:: nRF91 Series

      The following tables list the key agreement driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Key agreement driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_AGREEMENT_DRIVER`
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH`

         .. tab:: nrf_oberon

            .. list-table:: Key agreement driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key agreement algorithms
               * - Configuration automatically generated based on the enabled key agreement algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH` (limited to curve types secp224r1, secp256r1, secp384r1, and Curve25519)

.. _ug_crypto_supported_features_key_encapsulation_algorithms:

Key encapsulation algorithms
============================

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring key encapsulation algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported key encapsulation algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported key encapsulation algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Key encapsulation algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - ML-KEM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following tables list the supported key encapsulation algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Key encapsulation algorithm
                 - Configuration option
                 - nRF5340
               * - ML-KEM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`
                 - Experimental

   .. tab:: nRF54L Series

      The following tables list the supported key encapsulation algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Key encapsulation algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Key encapsulation algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ML-KEM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Key encapsulation algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ML-KEM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --

   .. tab:: nRF91 Series

      The following tables list the supported key encapsulation algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Key encapsulation algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - ML-KEM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

Key encapsulation driver
------------------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported key encapsulation algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the key encapsulation driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key encapsulation algorithms
               * - Configuration automatically generated based on the enabled key encapsulation algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`

   .. tab:: nRF53 Series

      The following tables list the key encapsulation driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key encapsulation algorithms
               * - Configuration automatically generated based on the enabled key encapsulation algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`

   .. tab:: nRF54L Series

      The following tables list the key encapsulation driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Key encapsulation driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key encapsulation algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_KEY_ENCAPSULATION_DRIVER`
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key encapsulation algorithms
               * - Configuration automatically generated based on the enabled key encapsulation algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`

   .. tab:: nRF91 Series

      The following tables list the key encapsulation driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key encapsulation driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported key encapsulation algorithms
               * - Configuration automatically generated based on the enabled key encapsulation algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_KEM`

.. _ug_crypto_supported_features_kdf_algorithms:

KDF algorithms
==============

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring KDF algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported KDF algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the supported KDF algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: KDF algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - KDF algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - HKDF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                 - Supported
                 - Supported
                 - Supported
               * - HKDF-Extract
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                 - Supported
                 - Supported
                 - Supported
               * - HKDF-Expand
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                 - Supported
                 - Supported
                 - Supported
               * - PBKDF2-HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                 - Supported
                 - Supported
                 - Supported
               * - PBKDF2-AES-CMAC-PRF-128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 PRF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 PSK to MS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 EC J-PAKE to PMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                 - Supported
                 - Supported
                 - Supported
               * - SP 800-108r1 CMAC w/counter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                 - Supported
                 - Supported
                 - Supported
               * - SP 800-108 HMAC counter mode
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`
                 - Supported
                 - Supported
                 - Supported
               * - WPA3-SAE hash-to-element
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_H2E`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following table lists the supported KDF algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: KDF algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - KDF algorithm
                 - Configuration option
                 - nRF5340
               * - HKDF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                 - Supported
               * - HKDF-Extract
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                 - Supported
               * - HKDF-Expand
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                 - Supported
               * - PBKDF2-HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                 - Supported
               * - PBKDF2-AES-CMAC-PRF-128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                 - Supported
               * - TLS 1.2 PRF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                 - Supported
               * - TLS 1.2 PSK to MS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                 - Supported
               * - TLS 1.2 EC J-PAKE to PMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                 - Supported
               * - SP 800-108r1 CMAC w/counter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                 - Supported
               * - SP 800-108 HMAC counter mode
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`
                 - Supported
               * - WPA3-SAE hash-to-element
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_H2E`
                 - Experimental

   .. tab:: nRF54H Series

      The following table lists the supported KDF algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: KDF algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - KDF algorithm
                 - Supported directive
                 - nRF54H20
               * - HKDF
                 - ``PSA_WANT_ALG_HKDF``
                 - Supported
               * - HKDF-Extract
                 - ``PSA_WANT_ALG_HKDF_EXTRACT``
                 - Supported
               * - HKDF-Expand
                 - ``PSA_WANT_ALG_HKDF_EXPAND``
                 - Supported
               * - PBKDF2-HMAC
                 - ``PSA_WANT_ALG_PBKDF2_HMAC``
                 - Supported
               * - PBKDF2-AES-CMAC-PRF-128
                 - ``PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128``
                 - Supported
               * - TLS 1.2 PRF
                 - ``PSA_WANT_ALG_TLS12_PRF``
                 - Supported
               * - TLS 1.2 PSK to MS
                 - ``PSA_WANT_ALG_TLS12_PSK_TO_MS``
                 - Supported
               * - TLS 1.2 EC J-PAKE to PMS
                 - ``PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS``
                 - Supported
               * - SP 800-108r1 CMAC w/counter
                 - ``PSA_WANT_ALG_SP800_108_COUNTER_CMAC``
                 - Supported
               * - SP 800-108 HMAC counter mode
                 - ``PSA_WANT_ALG_SP800_108_COUNTER_HMAC``
                 - --
               * - WPA3-SAE hash-to-element
                 - ``PSA_WANT_ALG_WPA3_SAE_H2E``
                 - --

   .. tab:: nRF54L Series

      The following tables list the supported KDF algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: KDF algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - KDF algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - HKDF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - HKDF-Extract
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - HKDF-Expand
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - PBKDF2-HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - PBKDF2-AES-CMAC-PRF-128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - TLS 1.2 PRF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - TLS 1.2 PSK to MS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - TLS 1.2 EC J-PAKE to PMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SP 800-108r1 CMAC w/counter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SP 800-108 HMAC counter mode
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - WPA3-SAE hash-to-element
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_H2E`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: KDF algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - KDF algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - HKDF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HKDF-Extract
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HKDF-Expand
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - PBKDF2-HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - PBKDF2-AES-CMAC-PRF-128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 PRF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 PSK to MS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 EC J-PAKE to PMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SP 800-108r1 CMAC w/counter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SP 800-108 HMAC counter mode
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - WPA3-SAE hash-to-element
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_H2E`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF91 Series

      The following table lists the supported KDF algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: KDF algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - KDF algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - HKDF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HKDF-Extract
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HKDF-Expand
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - PBKDF2-HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - PBKDF2-AES-CMAC-PRF-128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 PRF
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 PSK to MS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - TLS 1.2 EC J-PAKE to PMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SP 800-108r1 CMAC w/counter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SP 800-108 HMAC counter mode
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - WPA3-SAE hash-to-element
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_H2E`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF92 Series

      The following table lists the supported KDF algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: KDF algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - KDF algorithm
                 - Supported directive
                 - nRF9251
               * - HKDF
                 - ``PSA_WANT_ALG_HKDF``
                 - Supported
               * - HKDF-Extract
                 - ``PSA_WANT_ALG_HKDF_EXTRACT``
                 - Supported
               * - HKDF-Expand
                 - ``PSA_WANT_ALG_HKDF_EXPAND``
                 - Supported
               * - PBKDF2-HMAC
                 - ``PSA_WANT_ALG_PBKDF2_HMAC``
                 - Supported
               * - PBKDF2-AES-CMAC-PRF-128
                 - ``PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128``
                 - Supported
               * - TLS 1.2 PRF
                 - ``PSA_WANT_ALG_TLS12_PRF``
                 - Supported
               * - TLS 1.2 PSK to MS
                 - ``PSA_WANT_ALG_TLS12_PSK_TO_MS``
                 - Supported
               * - TLS 1.2 EC J-PAKE to PMS
                 - ``PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS``
                 - Supported
               * - SP 800-108r1 CMAC w/counter
                 - ``PSA_WANT_ALG_SP800_108_COUNTER_CMAC``
                 - Supported
               * - SP 800-108 HMAC counter mode
                 - ``PSA_WANT_ALG_SP800_108_COUNTER_HMAC``
                 - --
               * - WPA3-SAE hash-to-element
                 - ``PSA_WANT_ALG_WPA3_SAE_H2E``
                 - --

Key derivation function driver
------------------------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported KDF algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the KDF driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: KDF driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported KDF algorithms
               * - Configuration automatically generated based on the enabled KDF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`

   .. tab:: nRF53 Series

      The following table lists the KDF driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: KDF driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported KDF algorithms
               * - Configuration automatically generated based on the enabled KDF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`

   .. tab:: nRF54L Series

      The following tables list the KDF driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: KDF driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported KDF algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_KEY_DERIVATION_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`

         .. tab:: nrf_oberon

            .. list-table:: KDF driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported KDF algorithms
               * - Configuration automatically generated based on the enabled KDF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`

   .. tab:: nRF91 Series

      The following table lists the KDF driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: KDF driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported KDF algorithms
               * - Configuration automatically generated based on the enabled KDF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXTRACT`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HKDF_EXPAND`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PBKDF2_AES_CMAC_PRF_128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PRF`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_PSK_TO_MS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SP800_108_COUNTER_HMAC`

.. _ug_crypto_supported_features_key_wrap_algorithms:

Key wrapping algorithms
=======================

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring AES key wrapping algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported AES key wrapping algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported AES key wrapping algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key wrapping support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Key wrapping algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - AES Key wrap (AES-KW)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KW`
                 - Experimental
                 - Experimental
                 - Experimental
               * - AES Key wrap with Padding (AES-KWP)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KWP`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following tables list the supported AES key wrapping algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key wrapping support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Key wrapping algorithm
                 - Configuration option
                 - nRF5340
               * - AES Key wrap (AES-KW)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KW`
                 - Experimental
               * - AES Key wrap with Padding (AES-KWP)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KWP`
                 - Experimental

   .. tab:: nRF54L Series

      The following tables list the supported AES key wrapping algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Key wrapping support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Key wrapping algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - AES Key wrap (AES-KW)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KW`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental (with exceptions, see note)
                 - Experimental (with exceptions, see note)
                 - Experimental (with exceptions, see note)
                 - Experimental (with exceptions, see note)
                 - --
                 - --
               * - AES Key wrap with Padding (AES-KWP)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KWP`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental (with exceptions, see note)
                 - Experimental (with exceptions, see note)
                 - Experimental (with exceptions, see note)
                 - Experimental (with exceptions, see note)
                 - --
                 - --

            .. note::

               * The CRACEN driver does not support unwrapping RSA keys with ``psa_unwrap_key()``.
               * 192-bit keys are not supported for nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A when using the CRACEN driver.
                 See also :ref:`ug_crypto_supported_features_aes_key_sizes`.

         .. tab:: nrf_oberon

            .. list-table:: Key wrapping support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Key wrapping algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - AES Key wrap (AES-KW)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KW`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - AES Key wrap with Padding (AES-KWP)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KWP`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF91 Series

      The following tables list the supported AES key wrapping algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: Key wrapping support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Key wrapping algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - AES Key wrap (AES-KW)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KW`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - AES Key wrap with Padding (AES-KWP)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_KWP`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental


.. _ug_crypto_supported_features_mac_algorithms:

MAC algorithms
==============

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring MAC algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported MAC algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   Key size configuration for CMAC is supported as described in `AES key size configuration`_.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported MAC algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: MAC algorithm support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF52840
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported

            .. note::

               - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC` is limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC` is limited to SHA-1, SHA-224, and SHA-256

         .. tab:: nrf_oberon

            .. list-table:: MAC algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
                 - Supported
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following tables list the supported MAC algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: MAC algorithm support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF5340
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported

            .. note::

               - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC` is limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC` is limited to SHA-1, SHA-224, and SHA-256

         .. tab:: nrf_oberon

            .. list-table:: MAC algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF5340
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported

   .. tab:: nRF54H Series

      The following tables list the supported MAC algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: MAC algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Supported directive
                 - nRF54H20
               * - CMAC
                 - ``PSA_WANT_ALG_CMAC``
                 - Supported
               * - HMAC
                 - ``PSA_WANT_ALG_HMAC``
                 - Supported

            .. note::
               On the nRF54H20 SoC, 192-bit keys are not supported.
               See also :ref:`ug_crypto_supported_features_aes_key_sizes`.

   .. tab:: nRF54L Series

      The following tables list the supported MAC algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: MAC algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental (with exceptions, see note)
                 - Supported (with exceptions, see note)
                 - Supported (with exceptions, see note)
                 - Supported (with exceptions, see note)
                 - --
                 - --
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

            .. note::

               192-bit keys are not supported for nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A when using the CRACEN driver.
               See also :ref:`ug_crypto_supported_features_aes_key_sizes`.

         .. tab:: nrf_oberon

            .. list-table:: MAC algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following tables list the supported MAC algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: MAC algorithm support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

            .. note::

               - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC` is limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC` is limited to SHA-1, SHA-224, and SHA-256

         .. tab:: nrf_oberon

            .. list-table:: MAC algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following tables list the supported MAC algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: MAC algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - MAC algorithm
                 - Supported directive
                 - nRF9251
               * - CMAC
                 - ``PSA_WANT_ALG_CMAC``
                 - Supported
               * - HMAC
                 - ``PSA_WANT_ALG_HMAC``
                 - Supported

            .. note::
               On the nRF9251 SoC, CMAC does not support 192-bit keys.
               See also :ref:`ug_crypto_supported_features_aes_key_sizes`.

MAC driver
----------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported MAC algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the MAC driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: MAC driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_MAC_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC` (limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC` (limited to SHA-1, SHA-224, and SHA-256)

         .. tab:: nrf_oberon

            .. list-table:: MAC driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - Configuration automatically generated based on the enabled MAC algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`

   .. tab:: nRF53 Series

      The following tables list the MAC driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: MAC driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_MAC_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC` (limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC` (limited to SHA-1, SHA-224, and SHA-256)

         .. tab:: nrf_oberon

            .. list-table:: MAC driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - Configuration automatically generated based on the enabled MAC algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`

   .. tab:: nRF54L Series

      The following tables list the MAC driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: MAC driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_MAC_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC` (all AES key sizes except the 192-bit key size on nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`

         .. tab:: nrf_oberon

            .. list-table:: MAC driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - Configuration automatically generated based on the enabled MAC algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`

   .. tab:: nRF91 Series

      The following tables list the MAC driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: MAC driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_MAC_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC` (limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC` (limited to SHA-1, SHA-224, and SHA-256)

         .. tab:: nrf_oberon

            .. list-table:: MAC driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported MAC algorithms
               * - Configuration automatically generated based on the enabled MAC algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC`

.. _ug_crypto_supported_features_aead_algorithms:

AEAD algorithms
===============

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring AEAD algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported AEAD algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   Key size configuration for CCM and GCM is supported as described in `AES key size configuration`_.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported AEAD algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AEAD algorithm support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF52840
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - --
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - --
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - --

            .. note::

               :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM` is limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310.

         .. tab:: nrf_oberon

            .. list-table:: AEAD algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
                 - Supported
                 - Supported
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - Supported
                 - Supported
                 - Supported
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following tables list the supported AEAD algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AEAD algorithm support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF5340
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - Supported
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - --
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: AEAD algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF5340
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - Supported
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - Experimental
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - Experimental

   .. tab:: nRF54H Series

      The following tables list the supported AEAD algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: AEAD algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Supported directive
                 - nRF54H20
               * - CCM
                 - ``PSA_WANT_ALG_CCM``
                 - Supported
               * - GCM
                 - ``PSA_WANT_ALG_GCM``
                 - Supported
               * - ChaCha20-Poly1305
                 - ``PSA_WANT_ALG_CHACHA20_POLY1305``
                 - Supported
               * - XChaCha20-Poly1305
                 - ``PSA_WANT_ALG_XCHACHA20_POLY1305``
                 - --

            .. note::

               CRACEN only supports a 96-bit IV for AES GCM.

   .. tab:: nRF54L Series

      The following tables list the supported AEAD algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: AEAD algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental (with exceptions, see note)
                 - Supported (with exceptions, see note)
                 - Supported (with exceptions, see note)
                 - Supported (with exceptions, see note)
                 - --
                 - --
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

            .. note::

               * CRACEN only supports a 96-bit IV for AES GCM.
               * 192-bit keys are not supported for nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A when using the CRACEN driver.
                 See also :ref:`ug_crypto_supported_features_aes_key_sizes`.

         .. tab:: nrf_oberon

            .. list-table:: AEAD algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF91 Series

      The following tables list the supported AEAD algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AEAD algorithm support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - --
                 - --
                 - --
                 - --
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - --
                 - --
                 - --
                 - --
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - --
                 - --
                 - --
                 - --

            .. note::

               :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM` is limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310.

         .. tab:: nrf_oberon

            .. list-table:: AEAD algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - CCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - GCM
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - XChaCha20-Poly1305
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON AEAD128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF92 Series

      The following tables list the supported AEAD algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: AEAD algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - AEAD algorithm
                 - Supported directive
                 - nRF9251
               * - CCM
                 - ``PSA_WANT_ALG_CCM``
                 - Supported
               * - GCM
                 - ``PSA_WANT_ALG_GCM``
                 - Supported
               * - ChaCha20-Poly1305
                 - ``PSA_WANT_ALG_CHACHA20_POLY1305``
                 - Supported
               * - XChaCha20-Poly1305
                 - ``PSA_WANT_ALG_XCHACHA20_POLY1305``
                 - --

            .. note::

               CRACEN only supports a 96-bit IV for AES GCM.

AEAD driver
-----------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported AEAD algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the AEAD driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AEAD driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_AEAD_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM` (limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`

         .. tab:: nrf_oberon

            .. list-table:: AEAD driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - Configuration automatically generated based on the enabled AEAD algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`

   .. tab:: nRF53 Series

      The following tables list the AEAD driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AEAD driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_AEAD_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`

         .. tab:: nrf_oberon

            .. list-table:: AEAD driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - Configuration automatically generated based on the enabled AEAD algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`

   .. tab:: nRF54L Series

      The following tables list the AEAD driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: AEAD driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_AEAD_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM` (all AES key sizes except the 192-bit key size on nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`

         .. tab:: nrf_oberon

            .. list-table:: AEAD driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - Configuration automatically generated based on the enabled AEAD algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`

   .. tab:: nRF91 Series

      The following tables list the AEAD driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AEAD driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_AEAD_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM` (limited to AES key sizes of 128 bits on devices with Arm CryptoCell CC310)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`

         .. tab:: nrf_oberon

            .. list-table:: AEAD driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported AEAD algorithms
               * - Configuration automatically generated based on the enabled AEAD algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_GCM`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_CHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XCHACHA20_POLY1305`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_AEAD128`

.. _ug_crypto_supported_features_signature_algorithms:

Asymmetric signature algorithms
===============================

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring asymmetric signature algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported asymmetric signature algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   * The algorithm support when using ECC key types is dependent on one or more Kconfig options enabling curve support according to `ECC curve types`_.
   * RSA key size configuration is supported as described in `RSA key size configuration`_.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported asymmetric signature algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric signature algorithm support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF52840
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - --
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - --
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - --
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - --
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - --
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - --
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
                 - Supported
                 - Supported
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
                 - Supported
                 - Supported
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
                 - Supported
                 - Supported
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - Supported
                 - Supported
                 - Supported
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - Supported
                 - Supported
                 - Supported
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
                 - Supported
                 - Supported
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
                 - Supported
                 - Supported
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - Experimental
                 - Experimental
                 - Experimental
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - Experimental
                 - Experimental
                 - Experimental
               * - Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
               * - Deterministic ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
               * - Deterministic Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following tables list the supported asymmetric signature algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric signature algorithm support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF5340
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - --
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - --
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - --
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - --
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - --
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - --
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF5340
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - Supported
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - Supported
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - Experimental
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - Experimental
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - Experimental
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - Experimental
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - Experimental
               * - Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HASH_ML_DSA`
                 - Experimental
               * - Deterministic ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ML_DSA`
                 - Experimental
               * - Deterministic Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_HASH_ML_DSA`
                 - Experimental

            .. note::
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` is limited to ECC curve types secp224r1, secp256r1, and secp384r1.
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA` is limited to ECC curve type Ed25519.

   .. tab:: nRF54H Series

      The following tables list the supported asymmetric signature algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Asymmetric signature algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Supported directive
                 - nRF54H20
               * - ECDSA
                 - ``PSA_WANT_ALG_ECDSA``
                 - Supported
               * - ECDSA without hashing
                 - ``PSA_WANT_ALG_ECDSA_ANY``
                 - Supported
               * - ECDSA (deterministic)
                 - ``PSA_WANT_ALG_DETERMINISTIC_ECDSA``
                 - Supported
               * - PureEdDSA
                 - ``PSA_WANT_ALG_PURE_EDDSA``
                 - Supported
               * - HashEdDSA Edwards25519
                 - ``PSA_WANT_ALG_ED25519PH``
                 - Supported
               * - HashEdDSA Edwards448
                 - ``PSA_WANT_ALG_ED448PH``
                 - --
               * - RSA PKCS#1 v1.5 sign
                 - ``PSA_WANT_ALG_RSA_PKCS1V15_SIGN``
                 - --
               * - RSA PSS
                 - ``PSA_WANT_ALG_RSA_PSS``
                 - --
               * - HSS
                 - ``PSA_WANT_ALG_HSS``
                 - --
               * - LMS
                 - ``PSA_WANT_ALG_LMS``
                 - --
               * - ML-DSA
                 - ``PSA_WANT_ALG_ML_DSA``
                 - --
               * - XMSS
                 - ``PSA_WANT_ALG_XMSS``
                 - --
               * - XMSS-MT
                 - ``PSA_WANT_ALG_XMSS_MT``
                 - --

   .. tab:: nRF54L Series

      The following tables list the supported asymmetric signature algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Asymmetric signature algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
                 - --
               * - Deterministic ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
                 - --
               * - Deterministic Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - Deterministic ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - Deterministic Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --

            .. note::
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` is limited to ECC curve types secp224r1, secp256r1, and secp384r1.
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA` is limited to ECC curve type Ed25519.

   .. tab:: nRF91 Series

      The following tables list the supported asymmetric signature algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric signature algorithm support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - --
                 - --
                 - --
                 - --
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - --
                 - --
                 - --
                 - --
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - --
                 - --
                 - --
                 - --
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - --
                 - --
                 - --
                 - --
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - --
                 - --
                 - --
                 - --
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - ECDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ECDSA (deterministic)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - PureEdDSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HashEdDSA Edwards25519
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HashEdDSA Edwards448
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PKCS#1 v1.5 sign
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - LMS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - XMSS-MT
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - Deterministic ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - Deterministic Hash ML-DSA
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_HASH_ML_DSA`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

            .. note::
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` is limited to ECC curve types secp224r1, secp256r1, and secp384r1.
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA` is limited to ECC curve type Ed25519.

   .. tab:: nRF92 Series

      The following tables list the supported asymmetric signature algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Asymmetric signature algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric signature algorithm
                 - Supported directive
                 - nRF9251
               * - ECDSA
                 - ``PSA_WANT_ALG_ECDSA``
                 - Supported
               * - ECDSA without hashing
                 - ``PSA_WANT_ALG_ECDSA_ANY``
                 - Supported
               * - ECDSA (deterministic)
                 - ``PSA_WANT_ALG_DETERMINISTIC_ECDSA``
                 - Supported
               * - PureEdDSA
                 - ``PSA_WANT_ALG_PURE_EDDSA``
                 - Supported
               * - HashEdDSA Edwards25519
                 - ``PSA_WANT_ALG_ED25519PH``
                 - Supported
               * - HashEdDSA Edwards448
                 - ``PSA_WANT_ALG_ED448PH``
                 - --
               * - RSA PKCS#1 v1.5 sign
                 - ``PSA_WANT_ALG_RSA_PKCS1V15_SIGN``
                 - Supported
               * - RSA PSS
                 - ``PSA_WANT_ALG_RSA_PSS``
                 - Supported
               * - HSS
                 - ``PSA_WANT_ALG_HSS``
                 - --
               * - LMS
                 - ``PSA_WANT_ALG_LMS``
                 - --
               * - ML-DSA
                 - ``PSA_WANT_ALG_ML_DSA``
                 - --
               * - XMSS
                 - ``PSA_WANT_ALG_XMSS``
                 - --
               * - XMSS-MT
                 - ``PSA_WANT_ALG_XMSS_MT``
                 - --

Asymmetric signature driver
---------------------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported asymmetric signature algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the asymmetric signature driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric signature driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_ASYMMETRIC_SIGNATURE_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - Configuration automatically generated based on the enabled asymmetric signature algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` (limited to ECC curve types secp224r1, secp256r1, and secp384r1)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA` (limited to ECC curve type Ed25519)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`

   .. tab:: nRF53 Series

      The following tables list the asymmetric signature driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric signature driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_ASYMMETRIC_SIGNATURE_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - Configuration automatically generated based on the enabled asymmetric signature algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` (limited to ECC curve types secp224r1, secp256r1, and secp384r1)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA` (limited to ECC curve type Ed25519)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`

   .. tab:: nRF54L Series

      The following tables list the asymmetric signature driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Asymmetric signature driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_ASYMMETRIC_SIGNATURE_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ED448PH`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ED25519PH`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - Configuration automatically generated based on the enabled asymmetric signature algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` (limited to ECC curve types secp224r1, secp256r1, and secp384r1)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA` (limited to ECC curve type Ed25519)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`

   .. tab:: nRF91 Series

      The following tables list the asymmetric signature driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric signature driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_ASYMMETRIC_SIGNATURE_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric signature driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric signature algorithms
               * - Configuration automatically generated based on the enabled asymmetric signature algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` (limited to ECC curve types secp224r1, secp256r1, and secp384r1)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_DETERMINISTIC_ECDSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_PURE_EDDSA` (limited to ECC curve type Ed25519)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_SIGN`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_LMS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ML_DSA`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_XMSS_MT`

Asymmetric encryption algorithms
================================

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring asymmetric encryption algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported asymmetric encryption algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   RSA key size configuration is supported as described in `RSA key size configuration`_.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported asymmetric encryption algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric encryption algorithm support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF52840
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` is limited to key sizes ≤ 2048 bits.

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
                 - Supported
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported
                 - Supported
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` does not support RSA key pair generation.

   .. tab:: nRF53 Series

      The following tables list the supported asymmetric encryption algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric encryption algorithm support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF5340
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` is limited to key sizes ≤ 2048 bits.

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF5340
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` does not support RSA key pair generation.

   .. tab:: nRF54H Series

      The following tables list the supported asymmetric encryption algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Asymmetric encryption algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Supported directive
                 - nRF54H20
               * - RSA OAEP
                 - ``PSA_WANT_ALG_RSA_OAEP``
                 - --
               * - RSA PKCS#1 v1.5 crypt
                 - ``PSA_WANT_ALG_RSA_PKCS1V15_CRYPT``
                 - --

   .. tab:: nRF54L Series

      The following tables list the supported asymmetric encryption algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Asymmetric encryption algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` does not support RSA key pair generation.

   .. tab:: nRF91 Series

      The following tables list the supported asymmetric encryption algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric encryption algorithm support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` is limited to key sizes ≤ 2048 bits.

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - RSA OAEP
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` does not support RSA key pair generation.

   .. tab:: nRF92 Series

      The following tables list the supported asymmetric encryption algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Asymmetric encryption algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - Asymmetric encryption algorithm
                 - Supported directive
                 - nRF9251
               * - RSA OAEP
                 - ``PSA_WANT_ALG_RSA_OAEP``
                 - Supported
               * - RSA PKCS#1 v1.5 crypt
                 - ``PSA_WANT_ALG_RSA_PKCS1V15_CRYPT``
                 - Supported

Asymmetric encryption driver
----------------------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported asymmetric encryption algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the asymmetric encryption driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric encryption driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_ASYMMETRIC_ENCRYPTION_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` (limited to key sizes ≤ 2048 bits)

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - Configuration automatically generated based on the enabled asymmetric encryption algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` (does not support RSA key pair generation)

   .. tab:: nRF53 Series

      The following tables list the asymmetric encryption driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric encryption driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_ASYMMETRIC_ENCRYPTION_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` (limited to key sizes ≤ 2048 bits)

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - Configuration automatically generated based on the enabled asymmetric encryption algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` (does not support RSA key pair generation)

   .. tab:: nRF54L Series

      The following tables list the asymmetric encryption driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Asymmetric encryption driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_ASYMMETRIC_ENCRYPTION_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT`

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - Configuration automatically generated based on the enabled asymmetric encryption algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` (does not support RSA key pair generation)

   .. tab:: nRF91 Series

      The following tables list the asymmetric encryption driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Asymmetric encryption driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_ASYMMETRIC_ENCRYPTION_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` (limited to key sizes ≤ 2048 bits)

         .. tab:: nrf_oberon

            .. list-table:: Asymmetric encryption driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported asymmetric encryption algorithms
               * - Configuration automatically generated based on the enabled asymmetric encryption algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_OAEP`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_RSA_PKCS1V15_CRYPT` (does not support RSA key pair generation)

.. _ug_crypto_supported_features_ecc_curve_types:

ECC curve types
===============

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring ECC curve types that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported ECC curve types.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported ECC curve types for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC curve type support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF52840
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - Supported
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - --
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - --
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ECC curve type support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - --
                 - --
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - --
                 - --
                 - --
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - --
                 - --
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - --
                 - --
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - --
                 - --
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
                 - Supported
                 - Supported
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - Supported
                 - Supported
                 - Supported
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
                 - Supported
                 - Supported
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - Supported
                 - Supported
                 - Supported
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
                 - Supported
                 - Supported
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
                 - Supported
                 - Supported
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
                 - Supported
                 - Supported
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
                 - Supported
                 - Supported
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following tables list the supported ECC curve types for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC curve type support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF5340
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - Supported
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - --
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - --
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ECC curve type support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF5340
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - --
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - Supported
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - Supported
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - Supported

   .. tab:: nRF54H Series

      The following tables list the supported ECC curve types for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ECC curve type support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Supported directive
                 - nRF54H20
               * - BrainpoolP192r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_192``
                 - --
               * - BrainpoolP224r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_224``
                 - --
               * - BrainpoolP256r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_256``
                 - Supported
               * - BrainpoolP320r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_320``
                 - --
               * - BrainpoolP384r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_384``
                 - --
               * - BrainpoolP512r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_512``
                 - --
               * - Curve25519 (X25519)
                 - ``PSA_WANT_ECC_MONTGOMERY_255``
                 - Supported
               * - Curve448 (X448)
                 - ``PSA_WANT_ECC_MONTGOMERY_448``
                 - --
               * - Edwards25519 (Ed25519)
                 - ``PSA_WANT_ECC_TWISTED_EDWARDS_255``
                 - Supported
               * - Edwards448 (Ed448)
                 - ``PSA_WANT_ECC_TWISTED_EDWARDS_448``
                 - --
               * - secp256k1
                 - ``PSA_WANT_ECC_SECP_K1_256``
                 - --
               * - secp224r1
                 - ``PSA_WANT_ECC_SECP_R1_224``
                 - --
               * - secp256r1
                 - ``PSA_WANT_ECC_SECP_R1_256``
                 - Supported
               * - secp384r1
                 - ``PSA_WANT_ECC_SECP_R1_384``
                 - Supported
               * - secp521r1
                 - ``PSA_WANT_ECC_SECP_R1_521``
                 - Supported

   .. tab:: nRF54L Series

      The following tables list the supported ECC curve types for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: ECC curve type support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ECC curve type support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following tables list the supported ECC curve types for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC curve type support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - --
                 - --
                 - --
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - --
                 - --
                 - --
                 - --
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - --
                 - --
                 - --
                 - --
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ECC curve type support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - BrainpoolP224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP320r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                 - --
                 - --
                 - --
                 - --
               * - BrainpoolP512r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                 - --
                 - --
                 - --
                 - --
               * - Curve25519 (X25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Curve448 (X448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Edwards25519 (Ed25519)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Edwards448 (Ed448)
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp256k1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp224r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp256r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp384r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - secp521r1
                 - :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following tables list the supported ECC curve types for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ECC curve type support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - ECC curve type
                 - Supported directive
                 - nRF9251
               * - BrainpoolP192r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_192``
                 - --
               * - BrainpoolP224r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_224``
                 - --
               * - BrainpoolP256r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_256``
                 - Supported
               * - BrainpoolP320r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_320``
                 - --
               * - BrainpoolP384r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_384``
                 - Supported
               * - BrainpoolP512r1
                 - ``PSA_WANT_ECC_BRAINPOOL_P_R1_512``
                 - Supported
               * - Curve25519 (X25519)
                 - ``PSA_WANT_ECC_MONTGOMERY_255``
                 - Supported
               * - Curve448 (X448)
                 - ``PSA_WANT_ECC_MONTGOMERY_448``
                 - --
               * - Edwards25519 (Ed25519)
                 - ``PSA_WANT_ECC_TWISTED_EDWARDS_255``
                 - Supported
               * - Edwards448 (Ed448)
                 - ``PSA_WANT_ECC_TWISTED_EDWARDS_448``
                 - --
               * - secp256k1
                 - ``PSA_WANT_ECC_SECP_K1_256``
                 - --
               * - secp224r1
                 - ``PSA_WANT_ECC_SECP_R1_224``
                 - --
               * - secp256r1
                 - ``PSA_WANT_ECC_SECP_R1_256``
                 - Supported
               * - secp384r1
                 - ``PSA_WANT_ECC_SECP_R1_384``
                 - Supported
               * - secp521r1
                 - ``PSA_WANT_ECC_SECP_R1_521``
                 - Supported

ECC curve driver
----------------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported ECC curve types (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the ECC curve driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC curve driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`

         .. tab:: nrf_oberon

            .. list-table:: ECC curve driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - Configuration automatically generated based on the enabled ECC curve types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`

   .. tab:: nRF53 Series

      The following tables list the ECC curve driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC curve driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`

         .. tab:: nrf_oberon

            .. list-table:: ECC curve driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - Configuration automatically generated based on the enabled ECC curve types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`

   .. tab:: nRF54L Series

      The following tables list the ECC curve driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: ECC curve driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_320`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_521`

         .. tab:: nrf_oberon

            .. list-table:: ECC curve driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - Configuration automatically generated based on the enabled ECC curve types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`

   .. tab:: nRF91 Series

      The following tables list the ECC curve driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC curve driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_KEY_MANAGEMENT_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_BRAINPOOL_P_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_K1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`

         .. tab:: nrf_oberon

            .. list-table:: ECC curve driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported ECC curve types
               * - Configuration automatically generated based on the enabled ECC curve types. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_MONTGOMERY_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_255`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_TWISTED_EDWARDS_448`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ECC_SECP_R1_384`

.. _ug_crypto_supported_features_rng_algorithms:

RNG algorithms
==============

RNG uses PRNG seeded by entropy (also known as TRNG).
The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring RNG algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported RNG algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   * Both PRNG algorithms are NIST-qualified Cryptographically Secure Pseudo Random Number Generators (CSPRNG).
   * :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG` and :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` are custom configurations not described by the PSA Crypto specification.
   * If multiple PRNG algorithms are enabled at the same time, CTR-DRBG will be prioritized for random number generation through the front-end APIs for PSA Crypto.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported RNG algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RNG algorithm support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF52840
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - Supported

            .. note::
               - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM` is enabled by default for nRF52840.
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` is limited to 1024 bytes per request.

         .. tab:: nrf_oberon

            .. list-table:: RNG algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
                 - Supported
                 - Supported
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
                 - Supported
                 - Supported
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - Supported
                 - Supported
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` is implemented in software, with entropy provided by the hardware RNG peripheral.

   .. tab:: nRF53 Series

      The following tables list the supported RNG algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RNG algorithm support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF5340
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - Supported

            .. note::
               - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM` is enabled by default for nRF5340.
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` is limited to 1024 bytes per request.

         .. tab:: nrf_oberon

            .. list-table:: RNG algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF5340
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` is implemented in software, with entropy provided by the hardware RNG peripheral.

   .. tab:: nRF54H Series

      The following tables list the supported RNG algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: RNG algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Supported directive
                 - nRF54H20
               * - RNG support
                 - ``PSA_WANT_GENERATE_RANDOM``
                 - Supported
               * - CTR-DRBG
                 - ``PSA_WANT_ALG_CTR_DRBG``
                 - Supported
               * - HMAC-DRBG
                 - ``PSA_WANT_ALG_HMAC_DRBG``
                 - --

   .. tab:: nRF54L Series

      The following tables list the supported RNG algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: RNG algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

            .. note::

               A single ``psa_generate_random()`` call with the CRACEN driver returns at most 65536 bytes on nRF54L05, nRF54L10, and nRF54L15, and at most 8192 bytes on nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A.
               Larger requests return ``PSA_ERROR_INVALID_ARGUMENT``.

         .. tab:: nrf_oberon

            .. list-table:: RNG algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` is implemented in software, with entropy provided by the hardware RNG peripheral.

   .. tab:: nRF91 Series

      The following tables list the supported RNG algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RNG algorithm support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

            .. note::
               - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM` is enabled by default for nRF91 Series devices.
               - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` is limited to 1024 bytes per request.

         .. tab:: nrf_oberon

            .. list-table:: RNG algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - RNG support
                 - :kconfig:option:`CONFIG_PSA_WANT_GENERATE_RANDOM`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - CTR-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - HMAC-DRBG
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

            .. note::
               :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` is implemented in software, with entropy provided by the hardware RNG peripheral.

   .. tab:: nRF92 Series

      The following tables list the supported RNG algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: RNG algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - PRNG algorithm
                 - Supported directive
                 - nRF9251
               * - RNG support
                 - ``PSA_WANT_GENERATE_RANDOM``
                 - Supported
               * - CTR-DRBG
                 - ``PSA_WANT_ALG_CTR_DRBG``
                 - Supported
               * - HMAC-DRBG
                 - ``PSA_WANT_ALG_HMAC_DRBG``
                 - --

RNG driver
----------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported RNG algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the RNG driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RNG driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - Enabled by default for nRF52840, nRF91 Series, and nRF5340 devices
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` (limited to 1024 bytes per request)

         .. tab:: nrf_oberon

            .. list-table:: RNG driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - Configuration automatically generated based on the enabled RNG algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` (software implementation, entropy provided by the hardware RNG peripheral)

   .. tab:: nRF53 Series

      The following tables list the RNG driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RNG driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - Enabled by default for nRF52840, nRF91 Series, and nRF5340 devices
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` (limited to 1024 bytes per request)

         .. tab:: nrf_oberon

            .. list-table:: RNG driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - Configuration automatically generated based on the enabled RNG algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` (software implementation, entropy provided by the hardware RNG peripheral)

   .. tab:: nRF54L Series

      The following tables list the RNG driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: RNG driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_CTR_DRBG_DRIVER`
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`

         .. tab:: nrf_oberon

            .. list-table:: RNG driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - Configuration automatically generated based on the enabled RNG algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` (software implementation, entropy provided by the hardware RNG peripheral)

   .. tab:: nRF91 Series

      The following tables list the RNG driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RNG driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - Enabled by default for nRF52840, nRF91 Series, and nRF5340 devices
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` (limited to 1024 bytes per request)

         .. tab:: nrf_oberon

            .. list-table:: RNG driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported RNG algorithms
               * - Configuration automatically generated based on the enabled RNG algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_CTR_DRBG`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_HMAC_DRBG` (software implementation, entropy provided by the hardware RNG peripheral)

.. _ug_crypto_supported_features_hash_algorithms:

Hash algorithms
===============

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring hash algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported hash algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   The SHA-1 hash is weak and deprecated and is only recommended for use in legacy protocols.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported hash algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Hash algorithm support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF52840
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - --
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - --
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - --
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - --
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - --
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - --
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - --
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - --
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - --
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - --
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - --
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Hash algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - --
                 - --
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
                 - Supported
                 - Supported
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
                 - Supported
                 - Supported
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
                 - Supported
                 - Supported
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - Supported
                 - Supported
                 - Supported
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - Supported
                 - Supported
                 - Supported
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - Supported
                 - Supported
                 - Supported
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following tables list the supported hash algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Hash algorithm support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF5340
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - --
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - --
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - --
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - --
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - --
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - --
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - --
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - --
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - --
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - --
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - --
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Hash algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF5340
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - Supported
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - Supported
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - Supported
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - Supported
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - Supported
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - Supported
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - Experimental
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - Experimental
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - Experimental
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - Experimental
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - Supported
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - Experimental

   .. tab:: nRF54H Series

      The following tables list the supported hash algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Hash algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Supported directive
                 - nRF54H20
               * - AES MMO (Zigbee)
                 - ``PSA_WANT_ALG_AES_MMO_ZIGBEE``
                 - --
               * - SHA-1 (weak)
                 - ``PSA_WANT_ALG_SHA_1``
                 - Supported
               * - SHA-224
                 - ``PSA_WANT_ALG_SHA_224``
                 - --
               * - SHA-256
                 - ``PSA_WANT_ALG_SHA_256``
                 - Supported
               * - SHA-384
                 - ``PSA_WANT_ALG_SHA_384``
                 - Supported
               * - SHA-512
                 - ``PSA_WANT_ALG_SHA_512``
                 - Supported
               * - SHA3-224
                 - ``PSA_WANT_ALG_SHA3_224``
                 - --
               * - SHA3-256
                 - ``PSA_WANT_ALG_SHA3_256``
                 - Supported
               * - SHA3-384
                 - ``PSA_WANT_ALG_SHA3_384``
                 - Supported
               * - SHA3-512
                 - ``PSA_WANT_ALG_SHA3_512``
                 - Supported
               * - SHA-256/192
                 - ``PSA_WANT_ALG_SHA_256_192``
                 - --
               * - SHAKE128 256 bits
                 - ``PSA_WANT_ALG_SHAKE128_256``
                 - --
               * - SHAKE256 192 bits
                 - ``PSA_WANT_ALG_SHAKE256_192``
                 - --
               * - SHAKE256 256 bits
                 - ``PSA_WANT_ALG_SHAKE256_256``
                 - --
               * - SHAKE256 512 bits
                 - ``PSA_WANT_ALG_SHAKE256_512``
                 - Supported

   .. tab:: nRF54L Series

      The following tables list the supported hash algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Hash algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Hash algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF91 Series

      The following tables list the supported hash algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Hash algorithm support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - --
                 - --
                 - --
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - --
                 - --
                 - --
                 - --
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - --
                 - --
                 - --
                 - --
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - --
                 - --
                 - --
                 - --
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - --
                 - --
                 - --
                 - --
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - --
                 - --
                 - --
                 - --
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - --
                 - --
                 - --
                 - --
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - --
                 - --
                 - --
                 - --
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - --
                 - --
                 - --
                 - --
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - --
                 - --
                 - --
                 - --
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - --
                 - --
                 - --
                 - --
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - --
                 - --
                 - --
                 - --
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: Hash algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - AES MMO (Zigbee)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                 - --
                 - --
                 - --
                 - --
               * - SHA-1 (weak)
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-224
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-384
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA3-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SHA-256/192
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE128 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256 512 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - ASCON HASH256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF92 Series

      The following tables list the supported hash algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: Hash algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - Hash algorithm
                 - Supported directive
                 - nRF9251
               * - AES MMO (Zigbee)
                 - ``PSA_WANT_ALG_AES_MMO_ZIGBEE``
                 - --
               * - SHA-1 (weak)
                 - ``PSA_WANT_ALG_SHA_1``
                 - Supported
               * - SHA-224
                 - ``PSA_WANT_ALG_SHA_224``
                 - --
               * - SHA-256
                 - ``PSA_WANT_ALG_SHA_256``
                 - Supported
               * - SHA-384
                 - ``PSA_WANT_ALG_SHA_384``
                 - Supported
               * - SHA-512
                 - ``PSA_WANT_ALG_SHA_512``
                 - Supported
               * - SHA3-224
                 - ``PSA_WANT_ALG_SHA3_224``
                 - --
               * - SHA3-256
                 - ``PSA_WANT_ALG_SHA3_256``
                 - Supported
               * - SHA3-384
                 - ``PSA_WANT_ALG_SHA3_384``
                 - Supported
               * - SHA3-512
                 - ``PSA_WANT_ALG_SHA3_512``
                 - Supported
               * - SHA-256/192
                 - ``PSA_WANT_ALG_SHA_256_192``
                 - --
               * - SHAKE128 256 bits
                 - ``PSA_WANT_ALG_SHAKE128_256``
                 - --
               * - SHAKE256 192 bits
                 - ``PSA_WANT_ALG_SHAKE256_192``
                 - --
               * - SHAKE256 256 bits
                 - ``PSA_WANT_ALG_SHAKE256_256``
                 - --
               * - SHAKE256 512 bits
                 - ``PSA_WANT_ALG_SHAKE256_512``
                 - Supported

Hash driver
-----------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported hash algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the hash driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Hash driver support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_HASH_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`

         .. tab:: nrf_oberon

            .. list-table:: Hash driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - Configuration automatically generated based on the enabled hash algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`

   .. tab:: nRF53 Series

      The following tables list the hash driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Hash driver support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_HASH_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`

         .. tab:: nrf_oberon

            .. list-table:: Hash driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - Configuration automatically generated based on the enabled hash algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`

   .. tab:: nRF54L Series

      The following tables list the hash driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: Hash driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_HASH_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_AES_MMO_ZIGBEE`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA3_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`

         .. tab:: nrf_oberon

            .. list-table:: Hash driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - Configuration automatically generated based on the enabled hash algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`

   .. tab:: nRF91 Series

      The following tables list the hash driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: Hash driver support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CC3XX_HASH_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`

         .. tab:: nrf_oberon

            .. list-table:: Hash driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported hash algorithms
               * - Configuration automatically generated based on the enabled hash algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_1` (weak)
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_224`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_384`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_192`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256_512`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_HASH256`

.. _ug_crypto_supported_features_xof_algorithms:

Extendable-Output Function (XOF) algorithms
============================================

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring XOF algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported XOF algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the supported XOF algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: XOF algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - XOF algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - SHAKE128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON XOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON CXOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following table lists the supported XOF algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: XOF algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - XOF algorithm
                 - Configuration option
                 - nRF5340
               * - SHAKE128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                 - Experimental
               * - SHAKE256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                 - Experimental
               * - ASCON XOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                 - Experimental
               * - ASCON CXOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`
                 - Experimental

   .. tab:: nRF54L Series

      The following table lists the supported XOF algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: XOF algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - XOF algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - SHAKE128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - SHAKE256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ASCON XOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - ASCON CXOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

            .. note::

               - The output of SHAKE128 and SHAKE256 is limited to 65535 bytes (summed over all calls).
               - The CRACEN implementation of SHAKE128 and SHAKE256 is optimized for the ML-DSA and ML-KEM algorithms.

         .. tab:: nrf_oberon

            .. list-table:: XOF algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - XOF algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - SHAKE128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON XOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON CXOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF91 Series

      The following table lists the supported XOF algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: XOF algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - XOF algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - SHAKE128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SHAKE256
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON XOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ASCON CXOF128
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

XOF driver
----------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported XOF algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the XOF driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: XOF driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported XOF algorithms
               * - Configuration automatically generated based on the enabled XOF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`

   .. tab:: nRF53 Series

      The following table lists the XOF driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: XOF driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported XOF algorithms
               * - Configuration automatically generated based on the enabled XOF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`

   .. tab:: nRF54L Series

      The following table lists the XOF driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: XOF driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported XOF algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_XOF_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`

         .. tab:: nrf_oberon

            .. list-table:: XOF driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported XOF algorithms
               * - Configuration automatically generated based on the enabled XOF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`

   .. tab:: nRF91 Series

      The following table lists the XOF driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: XOF driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported XOF algorithms
               * - Configuration automatically generated based on the enabled XOF algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SHAKE256`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_XOF128`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_ASCON_CXOF128`

.. _ug_crypto_supported_features_pake_algorithms:

PAKE algorithms
===============

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring PAKE algorithms that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting and the corresponding ``CONFIG_PSA_USE_*`` Kconfig option, Oberon PSA Crypto selects the most appropriate driver for the supported PAKE algorithms.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the supported PAKE algorithms for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: PAKE algorithm support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - PAKE algorithm
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - EC J-PAKE
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ with HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ with CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ for Matter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                 - Supported
                 - Supported
                 - Supported
               * - SRP-6
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                 - Experimental
                 - Experimental
                 - Experimental
               * - SRP password hashing
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF53 Series

      The following table lists the supported PAKE algorithms for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: PAKE algorithm support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - PAKE algorithm
                 - Configuration option
                 - nRF5340
               * - EC J-PAKE
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                 - Supported
               * - SPAKE2+ with HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                 - Supported
               * - SPAKE2+ with CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                 - Supported
               * - SPAKE2+ for Matter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                 - Supported
               * - SRP-6
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                 - Experimental
               * - SRP password hashing
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`
                 - Experimental

   .. tab:: nRF54H Series

      The following table lists the supported PAKE algorithms for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: PAKE algorithm support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - PAKE algorithm
                 - Supported directive
                 - nRF54H20
               * - EC J-PAKE
                 - ``PSA_WANT_ALG_JPAKE``
                 - Supported
               * - SPAKE2+ with HMAC
                 - ``PSA_WANT_ALG_SPAKE2P_HMAC``
                 - Supported
               * - SPAKE2+ with CMAC
                 - ``PSA_WANT_ALG_SPAKE2P_CMAC``
                 - Supported
               * - SPAKE2+ for Matter
                 - ``PSA_WANT_ALG_SPAKE2P_MATTER``
                 - Supported
               * - SRP-6
                 - ``PSA_WANT_ALG_SRP_6``
                 - --
               * - SRP password hashing
                 - ``PSA_WANT_ALG_SRP_PASSWORD_HASH``
                 - --
               * - WPA3-SAE Fixed
                 - ``PSA_WANT_ALG_WPA3_SAE_FIXED``
                 - --
               * - WPA3-SAE GDH
                 - ``PSA_WANT_ALG_WPA3_SAE_GDH``
                 - --

   .. tab:: nRF54L Series

      The following tables list the supported PAKE algorithms for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: PAKE algorithm support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - PAKE algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - EC J-PAKE
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SPAKE2+ with HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SPAKE2+ with CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - SPAKE2+ for Matter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - SRP-6
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - SRP password hashing
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - WPA3-SAE fixed
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_FIXED`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - WPA3-SAE GDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_GDH`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --

            .. note::

               With the CRACEN driver:

               * SPAKE2+ with HMAC supports only SHA-256 (``PSA_ALG_SPAKE2P_HMAC(PSA_ALG_SHA_256)``).
               * SRP password hashing supports only SHA-512 (``PSA_ALG_SRP_PASSWORD_HASH(PSA_ALG_SHA_512)``).
               * WPA3-SAE (fixed and GDH) supports only SHA-256 with secp256r1 curve.

         .. tab:: nrf_oberon

            .. list-table:: PAKE algorithm support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - PAKE algorithm
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05
               * - EC J-PAKE
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ with HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ with CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ for Matter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SRP-6
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SRP password hashing
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - WPA3-SAE
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_FIXED`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - WPA3-SAE GDH
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_GDH`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF91 Series

      The following table lists the supported PAKE algorithms for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: PAKE algorithm support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - PAKE algorithm
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - EC J-PAKE
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ with HMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ with CMAC
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SPAKE2+ for Matter
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - SRP-6
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - SRP password hashing
                 - :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF92 Series

      The following table lists the supported PAKE algorithms for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: PAKE algorithm support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - PAKE algorithm
                 - Supported directive
                 - nRF9251
               * - EC J-PAKE
                 - ``PSA_WANT_ALG_JPAKE``
                 - Supported
               * - SPAKE2+ with HMAC
                 - ``PSA_WANT_ALG_SPAKE2P_HMAC``
                 - Supported
               * - SPAKE2+ with CMAC
                 - ``PSA_WANT_ALG_SPAKE2P_CMAC``
                 - Supported
               * - SPAKE2+ for Matter
                 - ``PSA_WANT_ALG_SPAKE2P_MATTER``
                 - Supported
               * - SRP-6
                 - ``PSA_WANT_ALG_SRP_6``
                 - --
               * - SRP password hashing
                 - ``PSA_WANT_ALG_SRP_PASSWORD_HASH``
                 - --
               * - WPA3-SAE Fixed
                 - ``PSA_WANT_ALG_WPA3_SAE_FIXED``
                 - --
               * - WPA3-SAE GDH
                 - ``PSA_WANT_ALG_WPA3_SAE_GDH``
                 - --

PAKE driver
-----------

The following tables show the ``CONFIG_PSA_USE_*`` Kconfig options for configuring driver preferences.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported PAKE algorithms (selected with the corresponding ``CONFIG_PSA_WANT_*``).

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the PAKE driver support for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: PAKE driver support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported PAKE algorithms
               * - Configuration automatically generated based on the enabled PAKE algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`

   .. tab:: nRF53 Series

      The following table lists the PAKE driver support for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: PAKE driver support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported PAKE algorithms
               * - Configuration automatically generated based on the enabled PAKE algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`

   .. tab:: nRF54L Series

      The following tables list the PAKE driver support for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: PAKE driver support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported PAKE algorithms
               * - :kconfig:option:`CONFIG_PSA_USE_CRACEN_PAKE_DRIVER`
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_FIXED`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_GDH`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_H2E`

         .. tab:: nrf_oberon

            .. list-table:: PAKE driver support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported PAKE algorithms
               * - Configuration automatically generated based on the enabled PAKE algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_FIXED`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_GDH`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_WPA3_SAE_H2E`

   .. tab:: nRF91 Series

      The following table lists the PAKE driver support for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: PAKE driver support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - Kconfig option
                 - Supported PAKE algorithms
               * - Configuration automatically generated based on the enabled PAKE algorithms. Acts as :ref:`software fallback <crypto_drivers_software_fallback>` for the other drivers.
                 - | :kconfig:option:`CONFIG_PSA_WANT_ALG_JPAKE`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_HMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_CMAC`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SPAKE2P_MATTER`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6`
                   | :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_PASSWORD_HASH`

.. _ug_crypto_supported_features_key_pair_ops:

Key pair operations
===================

The following sections list the supported key pair operation Kconfig options for different key types.
The Kconfig options follow the ``CONFIG_PSA_WANT_*`` configuration scheme, which is described in detail on the :ref:`crypto_drivers` page.

RSA key pair operations
-----------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring RSA key pair operations that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported RSA key pair operations.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. note::
   None of the drivers support deriving an RSA key pair from a key derivation operation.
   The :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE` Kconfig option is available, but enabling it does not add RSA key pair derivation support.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported RSA key pair operations for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RSA key pair operation support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF52840
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key pair operation support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --

   .. tab:: nRF53 Series

      The following tables list the supported RSA key pair operations for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RSA key pair operation support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF5340
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key pair operation support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF5340
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --

   .. tab:: nRF54H Series

      The following tables list the supported RSA key pair operations for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: RSA key pair operation support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Supported directive
                 - nRF54H20
               * - Basic
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_BASIC``
                 - --
               * - Import
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT``
                 - --
               * - Export
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT``
                 - --
               * - Generate
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE``
                 - --
               * - Derive
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE``
                 - --

   .. tab:: nRF54L Series

      The following tables list the supported RSA key pair operations for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: RSA key pair operation support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key pair operation support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

   .. tab:: nRF91 Series

      The following tables list the supported RSA key pair operations for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RSA key pair operation support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key pair operation support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --

   .. tab:: nRF92 Series

      The following tables list the supported RSA key pair operations for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: RSA key pair operation support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - RSA key pair operation
                 - Supported directive
                 - nRF9251
               * - Basic
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_BASIC``
                 - Supported
               * - Import
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT``
                 - Supported
               * - Export
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT``
                 - Supported
               * - Generate
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE``
                 - Supported
               * - Derive
                 - ``PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_DERIVE``
                 - --

SRP key pair operations
-----------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring SRP key pair operations that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported SRP key pair operations.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the supported SRP key pair operations for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: SRP key pair operation support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - SRP key pair operation
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following table lists the supported SRP key pair operations for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: SRP key pair operation support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - SRP key pair operation
                 - Configuration option
                 - nRF5340
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_EXPORT`
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_GENERATE`
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_DERIVE`
                 - Supported

   .. tab:: nRF54L Series

      The following tables list the supported SRP key pair operations for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. note::
               - The CRACEN driver supports SRP keys only when you also enable the :kconfig:option:`CONFIG_PSA_WANT_ALG_SRP_6` Kconfig option.
                 Without it, importing an SRP key pair or an SRP public key returns ``PSA_ERROR_NOT_SUPPORTED``.
               - The CRACEN implementation of SRP-6 uses only SHA-512, so also enable the :kconfig:option:`CONFIG_PSA_WANT_ALG_SHA_512` Kconfig option.
                 Exporting the public key from an SRP key pair using :c:func:`psa_export_public_key` is not supported.

            .. list-table:: SRP key pair operation support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - SRP key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_DERIVE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: SRP key pair operation support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - SRP key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following table lists the supported SRP key pair operations for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: SRP key pair operation support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - SRP key pair operation
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SRP_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

.. _ug_crypto_supported_features_spake2p_key_pair_ops:

SPAKE2P key pair operations
---------------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring SPAKE2P key pair operations that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported SPAKE2P key pair operations.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following table lists the supported SPAKE2P key pair operations for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: SPAKE2P key pair operation support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - SPAKE2P key pair operation
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following table lists the supported SPAKE2P key pair operations for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: SPAKE2P key pair operation support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - SPAKE2P key pair operation
                 - Configuration option
                 - nRF5340
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT`
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_GENERATE`
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_DERIVE`
                 - Supported

   .. tab:: nRF54H Series

      The following table lists the supported SPAKE2P key pair operations for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: SPAKE2P key pair operation support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - SPAKE2P key pair operation
                 - Supported directive
                 - nRF54H20
               * - Import
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_IMPORT``
                 - Supported
               * - Export
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT``
                 - Supported
               * - Generate
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_GENERATE``
                 - Supported
               * - Derive
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_DERIVE``
                 - Supported

   .. tab:: nRF54L Series

      The following tables list the supported SPAKE2P key pair operations for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: SPAKE2P key pair operation support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - SPAKE2P key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: SPAKE2P key pair operation support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - SPAKE2P key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following table lists the supported SPAKE2P key pair operations for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_oberon

            .. list-table:: SPAKE2P key pair operation support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - SPAKE2P key pair operation
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_GENERATE`
                 - --
                 - --
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following table lists the supported SPAKE2P key pair operations for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: SPAKE2P key pair operation support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - SPAKE2P key pair operation
                 - Supported directive
                 - nRF9251
               * - Import
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_IMPORT``
                 - Supported
               * - Export
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_EXPORT``
                 - Supported
               * - Generate
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_GENERATE``
                 - Supported
               * - Derive
                 - ``PSA_WANT_KEY_TYPE_SPAKE2P_KEY_PAIR_DERIVE``
                 - Supported

.. _ug_crypto_supported_features_ecc_key_pair:

ECC key pair operations
-----------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring ECC key pair operations that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported ECC key pair operations.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported ECC key pair operations for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC key pair operation support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF52840
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: ECC key pair operation support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following tables list the supported ECC key pair operations for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC key pair operation support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF5340
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: ECC key pair operation support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF5340
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported

   .. tab:: nRF54H Series

      The following tables list the supported ECC key pair operations for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ECC key pair operation support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Supported directive
                 - nRF54H20
               * - Generate
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE``
                 - Supported
               * - Import
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT``
                 - Supported
               * - Export
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT``
                 - Supported
               * - Derive
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE``
                 - Supported

   .. tab:: nRF54L Series

      The following tables list the supported ECC key pair operations for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: ECC key pair operation support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ECC key pair operation support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following tables list the supported ECC key pair operations for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ECC key pair operation support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: ECC key pair operation support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - Generate
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Import
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Export
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - Derive
                 - :kconfig:option:`CONFIG_PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following tables list the supported ECC key pair operations for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ECC key pair operation support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - ECC key pair operation
                 - Supported directive
                 - nRF9251
               * - Generate
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE``
                 - Supported
               * - Import
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT``
                 - Supported
               * - Export
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT``
                 - Supported
               * - Derive
                 - ``PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE``
                 - Supported

.. _ug_crypto_supported_features_key_size:

Key size configurations
=======================

The following sections list the supported AES, RSA, ML-DSA, and ML-KEM key size Kconfig options.
The Kconfig options follow the ``CONFIG_PSA_WANT_*`` configuration scheme, which is described in detail on the :ref:`crypto_drivers` page.

.. _ug_crypto_supported_features_aes_key_sizes:

AES key size configuration
--------------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring AES key sizes that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported AES key sizes.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported AES key sizes for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AES key size support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF52840
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - --
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: AES key size support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
                 - Supported
                 - Supported
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - Supported
                 - Supported
                 - Supported
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following tables list the supported AES key sizes for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AES key size support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF5340
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - Supported
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - Supported

         .. tab:: nrf_oberon

            .. list-table:: AES key size support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF5340
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - Supported
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - Supported

   .. tab:: nRF54H Series

      The following tables list the supported AES key sizes for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: AES key size support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Supported directive
                 - nRF54H20
               * - 128 bits
                 - ``PSA_WANT_AES_KEY_SIZE_128``
                 - Supported
               * - 192 bits
                 - ``PSA_WANT_AES_KEY_SIZE_192``
                 - Supported
               * - 256 bits
                 - ``PSA_WANT_AES_KEY_SIZE_256``
                 - Supported

   .. tab:: nRF54L Series

      The following tables list the supported AES key sizes for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: AES key size support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

            .. note::

               The CRACEN driver does not support 192-bit AES keys on nRF54LC10A, nRF54LM20A, nRF54LM20B, and nRF54LV10A.
               Operations with locally stored keys of this size return ``PSA_ERROR_NOT_SUPPORTED``.
               These keys cannot be imported, generated, or copied into the KMU, and a 192-bit key already stored in the KMU returns ``PSA_ERROR_NOT_PERMITTED`` when used.
               If the nrf_oberon driver is enabled (:kconfig:option:`CONFIG_PSA_CRYPTO_DRIVER_OBERON`), it serves cipher, AEAD, and CMAC operations with locally stored 192-bit keys.
               Key wrapping with a 192-bit wrapping key and CMAC-based key derivation with a 192-bit key are not available on these devices.

         .. tab:: nrf_oberon

            .. list-table:: AES key size support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following tables list the supported AES key sizes for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: AES key size support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - --
                 - --
                 - --
                 - --
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: AES key size support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - 128 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_128`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_192`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 256 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_AES_KEY_SIZE_256`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following tables list the supported AES key sizes for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: AES key size support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - AES key size
                 - Supported directive
                 - nRF9251
               * - 128 bits
                 - ``PSA_WANT_AES_KEY_SIZE_128``
                 - Supported
               * - 192 bits
                 - ``PSA_WANT_AES_KEY_SIZE_192``
                 - Supported
               * - 256 bits
                 - ``PSA_WANT_AES_KEY_SIZE_256``
                 - Supported

.. _ug_crypto_supported_features_rsa_key_sizes:

RSA key size configuration
--------------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring RSA key sizes that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported RSA key sizes.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported RSA key sizes for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RSA key size support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF52840
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - Supported
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - Supported
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - --
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - --
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - --
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key size support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - Supported
                 - Supported
                 - Supported
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - Supported
                 - Supported
                 - Supported
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
                 - Supported
                 - Supported
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - Supported
                 - Supported
                 - Supported
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - Supported
                 - Supported
                 - Supported
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - Supported
                 - Supported
                 - Supported
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF53 Series

      The following tables list the supported RSA key sizes for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RSA key size support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF5340
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - Supported
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - Supported
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - Supported
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - --
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - --
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key size support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF5340
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - Supported
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - Supported
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - Supported
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - Supported
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - Supported
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - Supported

   .. tab:: nRF54H Series

      The following tables list the supported RSA key sizes for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: RSA key size support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Supported directive
                 - nRF54H20
               * - 1024 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_1024``
                 - --
               * - 1536 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_1536``
                 - --
               * - 2048 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_2048``
                 - --
               * - 3072 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_3072``
                 - --
               * - 4096 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_4096``
                 - --
               * - 6144 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_6144``
                 - --
               * - 8192 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_8192``
                 - --

   .. tab:: nRF54L Series

      The following tables list the supported RSA key sizes for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: RSA key size support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key size support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF91 Series

      The following tables list the supported RSA key sizes for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: RSA key size support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - --
                 - --
                 - --
                 - --
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - --
                 - --
                 - --
                 - --
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - --
                 - --
                 - --
                 - --
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: RSA key size support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161
               * - 1024 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1024`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 1536 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_1536`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 2048 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_2048`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 3072 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_3072`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 4096 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_4096`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 6144 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_6144`
                 - Supported
                 - Supported
                 - Supported
                 - Supported
               * - 8192 bits
                 - :kconfig:option:`CONFIG_PSA_WANT_RSA_KEY_SIZE_8192`
                 - Supported
                 - Supported
                 - Supported
                 - Supported

   .. tab:: nRF92 Series

      The following tables list the supported RSA key sizes for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: RSA key size support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - RSA key size
                 - Supported directive
                 - nRF9251
               * - 1024 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_1024``
                 - --
               * - 1536 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_1536``
                 - --
               * - 2048 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_2048``
                 - Supported
               * - 3072 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_3072``
                 - Supported
               * - 4096 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_4096``
                 - Supported
               * - 6144 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_6144``
                 - --
               * - 8192 bits
                 - ``PSA_WANT_RSA_KEY_SIZE_8192``
                 - --

            .. note::
               On the nRF9251 SoC, ``PSA_MAX_RSA_KEY_BITS`` is set to 4096.

.. _ug_crypto_supported_features_ml_dsa_key_sizes:

ML-DSA key size configuration
-----------------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring ML-DSA key sizes that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported ML-DSA key sizes.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported ML-DSA key sizes for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ML-DSA key size support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Configuration option
                 - nRF52840

               * - ML-DSA-44
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                 - --
               * - ML-DSA-65
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                 - --
               * - ML-DSA-87
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ML-DSA key size support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840

               * - ML-DSA-44
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA-65
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA-87
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                 - Experimental
                 - Experimental
                 - Experimental


   .. tab:: nRF53 Series

      The following tables list the supported ML-DSA key sizes for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ML-DSA key size support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Configuration option
                 - nRF5340

               * - ML-DSA-44
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                 - --
               * - ML-DSA-65
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                 - --
               * - ML-DSA-87
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ML-DSA key size support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Configuration option
                 - nRF5340

               * - ML-DSA-44
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                 - Experimental
               * - ML-DSA-65
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                 - Experimental
               * - ML-DSA-87
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                 - Experimental


   .. tab:: nRF54H Series

      The following tables list the supported ML-DSA key sizes for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ML-DSA key size support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Supported directive
                 - nRF54H20

               * - ML-DSA-44
                 - ``PSA_WANT_ML_DSA_KEY_SIZE_44``
                 - --
               * - ML-DSA-65
                 - ``PSA_WANT_ML_DSA_KEY_SIZE_65``
                 - --
               * - ML-DSA-87
                 - ``PSA_WANT_ML_DSA_KEY_SIZE_87``
                 - --


   .. tab:: nRF54L Series

      The following tables list the supported ML-DSA key sizes for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: ML-DSA key size support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

              * - ML-DSA key size
                - Configuration option
                - nRF54L05
                - nRF54L10
                - nRF54L15
                - nRF54LC10A
                - nRF54LM20A
                - nRF54LM20B
                - nRF54LV10A
                - nRF54LS05A
                - nRF54LS05B

              * - ML-DSA-44
                - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-DSA-65
                - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-DSA-87
                - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --

         .. tab:: nrf_oberon

            .. list-table:: ML-DSA key size support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B

               * - ML-DSA-44
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-DSA-65
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-DSA-87
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --


   .. tab:: nRF91 Series

      The following tables list the supported ML-DSA key sizes for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ML-DSA key size support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161

               * - ML-DSA-44
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA-65
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                 - --
                 - --
                 - --
                 - --
               * - ML-DSA-87
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ML-DSA key size support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161

               * - ML-DSA-44
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_44`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA-65
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_65`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-DSA-87
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_DSA_KEY_SIZE_87`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF92 Series

      The following tables list the supported ML-DSA key sizes for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ML-DSA key size support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - ML-DSA key size
                 - Supported directive
                 - nRF9251

               * - ML-DSA-44
                 - ``PSA_WANT_ML_DSA_KEY_SIZE_44``
                 - --
               * - ML-DSA-65
                 - ``PSA_WANT_ML_DSA_KEY_SIZE_65``
                 - --
               * - ML-DSA-87
                 - ``PSA_WANT_ML_DSA_KEY_SIZE_87``
                 - --


.. _ug_crypto_supported_features_ml_kem_key_sizes:

ML-KEM key size configuration
-----------------------------

The following tables show the ``CONFIG_PSA_WANT_*`` Kconfig options for configuring ML-KEM key sizes that Oberon PSA Crypto should add support for in the application at compile time.
Based on this setting, Oberon PSA Crypto selects the most appropriate driver for the supported ML-KEM key sizes.

The options are grouped by Series and drivers available for the device Series, and support level for each device is listed.

.. tabs::

   .. tab:: nRF52 Series

      The following tables list the supported ML-KEM key sizes for nRF52 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ML-KEM key size support (nrf_cc3xx driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Configuration option
                 - nRF52840

               * - ML-KEM-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                 - --
               * - ML-KEM-768
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                 - --
               * - ML-KEM-1024
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ML-KEM key size support (nrf_oberon driver) - nRF52 Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Configuration option
                 - nRF52832
                 - nRF52833
                 - nRF52840

               * - ML-KEM-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM-768
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM-1024
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                 - Experimental
                 - Experimental
                 - Experimental


   .. tab:: nRF53 Series

      The following tables list the supported ML-KEM key sizes for nRF53 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ML-KEM key size support (nrf_cc3xx driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Configuration option
                 - nRF5340

               * - ML-KEM-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                 - --
               * - ML-KEM-768
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                 - --
               * - ML-KEM-1024
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ML-KEM key size support (nrf_oberon driver) - nRF53 Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Configuration option
                 - nRF5340

               * - ML-KEM-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                 - Experimental
               * - ML-KEM-768
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                 - Experimental
               * - ML-KEM-1024
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                 - Experimental


   .. tab:: nRF54H Series

      The following tables list the supported ML-KEM key sizes for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF54H Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ML-KEM key size support (CRACEN driver through IronSide SE) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Supported directive
                 - nRF54H20

               * - ML-KEM-512
                 - ``PSA_WANT_ML_KEM_KEY_SIZE_512``
                 - --
               * - ML-KEM-768
                 - ``PSA_WANT_ML_KEM_KEY_SIZE_768``
                 - --
               * - ML-KEM-1024
                 - ``PSA_WANT_ML_KEM_KEY_SIZE_1024``
                 - --


   .. tab:: nRF54L Series

      The following tables list the supported ML-KEM key sizes for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. list-table:: ML-KEM key size support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

              * - ML-KEM key size
                - Configuration option
                - nRF54L05
                - nRF54L10
                - nRF54L15
                - nRF54LC10A
                - nRF54LM20A
                - nRF54LM20B
                - nRF54LV10A
                - nRF54LS05A
                - nRF54LS05B

              * - ML-KEM-512
                - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-KEM-768
                - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --
              * - ML-KEM-1024
                - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - Experimental
                - --
                - --

         .. tab:: nrf_oberon

            .. list-table:: ML-KEM key size support (nrf_oberon driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Configuration option
                 - nRF54L05
                 - nRF54L10
                 - nRF54L15
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B

               * - ML-KEM-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-KEM-768
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --
               * - ML-KEM-1024
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
                 - --
                 - --


   .. tab:: nRF91 Series

      The following tables list the supported ML-KEM key sizes for nRF91 Series devices.

      .. tabs::

         .. tab:: nrf_cc3xx

            .. list-table:: ML-KEM key size support (nrf_cc3xx driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161

               * - ML-KEM-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                 - --
                 - --
                 - --
                 - --
               * - ML-KEM-768
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                 - --
                 - --
                 - --
                 - --
               * - ML-KEM-1024
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                 - --
                 - --
                 - --
                 - --

         .. tab:: nrf_oberon

            .. list-table:: ML-KEM key size support (nrf_oberon driver) - nRF91 Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Configuration option
                 - nRF9131
                 - nRF9151
                 - nRF9160
                 - nRF9161

               * - ML-KEM-512
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_512`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM-768
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_768`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental
               * - ML-KEM-1024
                 - :kconfig:option:`CONFIG_PSA_WANT_ML_KEM_KEY_SIZE_1024`
                 - Experimental
                 - Experimental
                 - Experimental
                 - Experimental

   .. tab:: nRF92 Series

      The following tables list the supported ML-KEM key sizes for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            The nRF92 Series devices do not use the CRACEN driver directly for cryptographic operations.
            The :ref:`CRACEN hardware peripheral <ug_kmu_guides_cracen_overview>` is used alongside Oberon PSA Core and the CRACEN driver within the :ref:`IronSide Secure Enclave firmware <ug_crypto_architecture_implementation_standards_ironside>`.

            The |ISE| implements a fixed set of features and algorithms that cannot be changed by the user.

            .. list-table:: ML-KEM key size support (CRACEN driver through IronSide SE) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - ML-KEM key size
                 - Supported directive
                 - nRF9251

               * - ML-KEM-512
                 - ``PSA_WANT_ML_KEM_KEY_SIZE_512``
                 - --
               * - ML-KEM-768
                 - ``PSA_WANT_ML_KEM_KEY_SIZE_768``
                 - --
               * - ML-KEM-1024
                 - ``PSA_WANT_ML_KEM_KEY_SIZE_1024``
                 - --


.. _ug_crypto_supported_features_countermeasures:

Side-channel countermeasures
============================

The following tables show the Kconfig options for configuring :ref:`side-channel countermeasures <ug_kmu_cracen_countermeasures>`.
These countermeasures are available on the CRACEN peripheral and protect private key operations against power analysis attacks.

The options are grouped by Series and support level for each device is listed.
The countermeasures are available only on the :ref:`CRACEN driver <crypto_drivers_cracen>`.

.. tabs::

   .. tab:: nRF54H Series

      The following table lists the supported side-channel countermeasures for nRF54H Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. note::
               On the nRF54H20 SoC, countermeasures configuration is part of the |ISE| firmware and cannot be customized.

            .. list-table:: Side-channel countermeasures support (CRACEN driver) - nRF54H Series
               :header-rows: 1
               :widths: auto

               * - Countermeasure
                 - Configuration option
                 - nRF54H20
               * - ECC scalar randomization
                 - :kconfig:option:`CONFIG_CRACEN_ECC_COUNTERMEASURES`
                 - Enabled in |ISE| 23.7.0 or later
               * - ECC projective coordinate randomization
                 - :kconfig:option:`CONFIG_CRACEN_ECC_COUNTERMEASURES`
                 - Enabled in |ISE| 23.7.0 or later
               * - ECC extended (Montgomery/Edwards)
                 - :kconfig:option:`CONFIG_CRACEN_LITE_ECC_COUNTERMEASURES_EXTENDED`
                 - --
               * - RSA exponent randomization
                 - :kconfig:option:`CONFIG_CRACEN_RSA_COUNTERMEASURES`
                 - --
               * - RSA modulus randomization
                 - :kconfig:option:`CONFIG_CRACEN_RSA_COUNTERMEASURES`
                 - --

   .. tab:: nRF54L Series

      The following table lists the supported side-channel countermeasures for nRF54L Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. note::
               :kconfig:option:`CONFIG_CRACEN_LITE_ECC_COUNTERMEASURES_EXTENDED` does not support scalar blinding for Montgomery curve multiplication (X25519, X448).

               nRF54L15, nRF54L10, and nRF54L05 do not support countermeasures for Montgomery curve multiplication (X25519, X448), EdDSA base point multiplication, and Edwards point multiplication.

            .. list-table:: Side-channel countermeasures support (CRACEN driver) - nRF54L Series
               :header-rows: 1
               :widths: auto

               * - Countermeasure
                 - Configuration option
                 - nRF54L15
                 - nRF54L10
                 - nRF54L05
                 - nRF54LC10A
                 - nRF54LM20A
                 - nRF54LM20B
                 - nRF54LV10A
                 - nRF54LS05A
                 - nRF54LS05B
               * - ECC scalar randomization
                 - :kconfig:option:`CONFIG_CRACEN_ECC_COUNTERMEASURES`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - ECC projective coordinate randomization
                 - :kconfig:option:`CONFIG_CRACEN_ECC_COUNTERMEASURES`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - ECC extended (Montgomery/Edwards)
                 - :kconfig:option:`CONFIG_CRACEN_LITE_ECC_COUNTERMEASURES_EXTENDED` (see note above)
                 - --
                 - --
                 - --
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - RSA exponent randomization
                 - :kconfig:option:`CONFIG_CRACEN_RSA_COUNTERMEASURES`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --
               * - RSA modulus randomization
                 - :kconfig:option:`CONFIG_CRACEN_RSA_COUNTERMEASURES`
                 - Supported
                 - Supported
                 - Supported
                 - Experimental
                 - Supported
                 - Supported
                 - Supported
                 - --
                 - --

   .. tab:: nRF92 Series

      The following table lists the supported side-channel countermeasures for nRF92 Series devices.

      .. tabs::

         .. tab:: CRACEN

            .. note::
               On the nRF9251 SoC, countermeasures configuration is part of the |ISE| firmware and cannot be customized.

            .. list-table:: Side-channel countermeasures support (CRACEN driver) - nRF92 Series
               :header-rows: 1
               :widths: auto

               * - Countermeasure
                 - Configuration option
                 - nRF9251
               * - ECC scalar randomization
                 - :kconfig:option:`CONFIG_CRACEN_ECC_COUNTERMEASURES`
                 - Enabled in |ISE| 23.7.0 or later
               * - ECC projective coordinate randomization
                 - :kconfig:option:`CONFIG_CRACEN_ECC_COUNTERMEASURES`
                 - Enabled in |ISE| 23.7.0 or later
               * - ECC extended (Montgomery/Edwards)
                 - :kconfig:option:`CONFIG_CRACEN_LITE_ECC_COUNTERMEASURES_EXTENDED`
                 - --
               * - RSA exponent randomization
                 - :kconfig:option:`CONFIG_CRACEN_RSA_COUNTERMEASURES`
                 - --
               * - RSA modulus randomization
                 - :kconfig:option:`CONFIG_CRACEN_RSA_COUNTERMEASURES`
                 - --
