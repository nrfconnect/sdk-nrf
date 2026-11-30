.. _ug_tls_configuration:

Configuring TLS, DTLS, and X.509 (Mbed TLS)
###########################################

.. contents::
   :local:
   :depth: 2

This page explains when your application needs Mbed TLS and how to configure it together with :ref:`PSA Crypto <ug_crypto_index>`.

Overview
********

Mbed TLS in the |NCS| provides the following features:

* The TLS and DTLS protocols
* X.509 certificate parsing and writing

Mbed TLS in the |NCS| does not provide cryptographic APIs.
For cryptographic operations, such as encryption, signing, or hashing, use the PSA Crypto API.
For more information, see :ref:`nrf_security_config` and :ref:`psa_crypto_support`.

For the Mbed TLS version included in the |NCS|, see :ref:`security_index`.

.. note::
   If you are migrating from Mbed TLS 3.x, see :ref:`migration_3.4`.

Integration through Zephyr
==========================

The |NCS| uses the Mbed TLS integration from Zephyr (:kconfig:option:`CONFIG_MBEDTLS_BUILTIN`).
Zephyr provides the following parts:

* The ``CONFIG_MBEDTLS_*`` Kconfig options and the build integration of the Mbed TLS library.
* The :ref:`TLS socket layer <zephyr:secure_sockets_interface>`, which runs the TLS handshake for sockets created with the TLS protocols.
* The :ref:`TLS credentials subsystem <zephyr:sockets_tls_credentials_subsys>`, which stores the certificates and keys that TLS sockets use.
* The Mbed TLS heap (:kconfig:option:`CONFIG_MBEDTLS_ENABLE_HEAP`) and debug hook (:kconfig:option:`CONFIG_MBEDTLS_DEBUG`).

Mbed TLS calls the PSA Crypto API for all cryptographic operations.
The PSA Crypto implementation that serves these calls depends on the build target (see :ref:`ug_crypto_architecture`):

* On Nordic Semiconductor's Arm cores, the nRF Security subsystem replaces the TF-PSA-Crypto library used in Zephyr with :ref:`Oberon PSA Crypto <ug_crypto_architecture_implementation_standards_oberon>` (:kconfig:option:`CONFIG_TF_PSA_CRYPTO_CUSTOM`) and the available hardware drivers.
* On board targets with :ref:`security by separation <app_boards_spe_nspe>` (``*/ns``), Mbed TLS runs in the Non-Secure Processing Environment and its PSA Crypto calls go to the :ref:`TF-M Crypto Service <ug_crypto_architecture_implementation_standards_tfm>`.
  Some options differ on these board targets.
  For an example, see the ``*_ns.conf`` files in the :file:`boards` directory of the :ref:`crypto_tls` sample.
* On the nRF54H20 SoC, the PSA Crypto calls go to :ref:`IronSide Secure Enclave <ug_crypto_architecture_implementation_standards_ironside>`.
* On other cores, for example on ``native_sim``, Zephyr's TF-PSA-Crypto library serves the PSA Crypto calls.

In all cases, every TLS feature you enable must have the matching PSA Crypto algorithms and key types enabled through the ``CONFIG_PSA_WANT_*`` Kconfig options.
For the algorithms that each nRF Security driver supports, see :ref:`ug_crypto_supported_features`.
To avoid setting these options manually, enable the required features through cipher suites, as described in `Cipher suites`_.

Usage scenarios
===============

The following table lists the common ways to use TLS in the |NCS| and where Mbed TLS fits in each of them.

.. list-table::
   :header-rows: 1
   :widths: auto

   * - Scenario
     - Mbed TLS needed
     - What to configure
   * - TLS or DTLS through Zephyr sockets with the native networking stack, for example over Wi-Fi, Ethernet, or on ``native_sim``.
       This includes libraries that use TLS sockets, such as MQTT.
     - Yes
     - Enable :kconfig:option:`CONFIG_NET_SOCKETS_SOCKOPT_TLS` and follow this page.
   * - TLS or DTLS offloaded to the nRF91 Series modem.
     - No
     - The modem implements TLS.
       Provision the credentials to the modem using the :ref:`modem_key_mgmt` library.
       For more information, see :ref:`nrf_modem_lib_readme`.
   * - TLS on an nRF91 Series device without modem offloading.
     - Yes
     - Follow this page.
       For an example, see the :file:`overlay-tfm-nrf91.conf` overlay of the :ref:`https_client` sample.
   * - :ref:`Thread <ug_thread>` commissioning (joiner or commissioner), CoAPS, or Bluetooth LE TCAT.
     - Yes, enabled by the stack
     - The OpenThread integration sets the default values of the Mbed TLS options it needs.
   * - :ref:`Wi-Fi Enterprise (EAP-TLS) <ug_nrf70_wifi_enterprise_mode>` with the WPA supplicant.
     - Yes, enabled by the stack
     - Build with the ``nordic-wifi-enterprise`` snippet.
       It enables :kconfig:option:`CONFIG_WIFI_NM_WPA_SUPPLICANT_CRYPTO_ENTERPRISE`, and the Wi-Fi crypto integration then enables Mbed TLS and the options it needs.
       Private keys encrypted with DES are not supported.
       Wi-Fi Personal (WPA2 and WPA3) does not use Mbed TLS.
   * - Direct use of the Mbed TLS API, for example ``mbedtls_ssl_*()`` functions.
     - Yes
     - Enable :kconfig:option:`CONFIG_MBEDTLS` and follow this page.
       The TLS options become available only under the conditions listed in `Enabling Mbed TLS`_.
       To get debug messages, register the Mbed TLS debug hook in your application.

Enabling Mbed TLS
*****************

The :kconfig:option:`CONFIG_MBEDTLS` Kconfig option enables the Mbed TLS library.
With the native networking stack (:kconfig:option:`CONFIG_NET_NATIVE`), setting the :kconfig:option:`CONFIG_NET_SOCKETS_SOCKOPT_TLS` Kconfig option enables Mbed TLS and PSA Crypto automatically.

On Nordic Semiconductor's Arm cores, nRF Security makes the TLS and X.509 options available under the following conditions:

* TLS and DTLS options (for example, ``CONFIG_MBEDTLS_SSL_*``) - When :kconfig:option:`CONFIG_NET_SOCKETS_SOCKOPT_TLS` is enabled or when a protocol stack that uses TLS enables them.
  TLS also enables the X.509 options.
* X.509 options (``CONFIG_MBEDTLS_X509_*``) - When :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDSA` or :kconfig:option:`CONFIG_PSA_WANT_ALG_ECDH` is enabled.

.. note::
   Some TF-PSA-Crypto Kconfig options use the ``MBEDTLS_`` prefix even when :kconfig:option:`CONFIG_MBEDTLS` is disabled.
   These options configure the crypto stack, not Mbed TLS.

TLS protocol versions
*********************

The following options select the protocol version:

* TLS 1.2 - :kconfig:option:`CONFIG_MBEDTLS_SSL_PROTO_TLS1_2`, enabled by default.
* TLS 1.3 - :kconfig:option:`CONFIG_MBEDTLS_SSL_PROTO_TLS1_3`.
  Also enable at least one of the ``CONFIG_MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_*`` Kconfig options and one ``CONFIG_MBEDTLS_CIPHERSUITE_TLS1_3_*`` Kconfig option.
* DTLS - :kconfig:option:`CONFIG_NET_SOCKETS_ENABLE_DTLS`, which also enables TLS 1.2 and DTLS support.
  DTLS also requires :kconfig:option:`CONFIG_NET_UDP`.

Support depends on the SoC and the cryptographic driver.
For the TLS version support for each board target, see the :ref:`crypto_tls` sample.

Cipher suites
*************

Enable cipher suites with the ``CONFIG_MBEDTLS_CIPHERSUITE_*`` Kconfig options.
Each option selects the protocol features and PSA Crypto algorithms that the cipher suite needs.
For example, the :kconfig:option:`CONFIG_MBEDTLS_CIPHERSUITE_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256` Kconfig option selects the following:

* TLS 1.2 and X.509 certificate parsing
* The ECDHE-ECDSA key exchange
* The PSA Crypto algorithms and key types that the cipher suite needs

Alternatively, you can enable the PSA Crypto algorithms directly.
The key exchange options (``CONFIG_MBEDTLS_KEY_EXCHANGE_*``) are enabled by default when the PSA Crypto algorithms they need are available, except in OpenThread builds, where the OpenThread integration sets them.
For an example of this approach, see the :file:`overlay-tfm-nrf91.conf` overlay of the :ref:`https_client` sample.

Either way, the enabled cipher suites must match the key type of the certificates used by the peer, for example ECDSA or RSA.

The :kconfig:option:`CONFIG_MBEDTLS_SSL_CIPHERSUITES` Kconfig option can only restrict or reorder the cipher suites that are already enabled.
It does not enable any cipher suites or check that the required PSA Crypto algorithms are available.

Example configuration
*********************

The :ref:`crypto_tls` sample is a working TLS client and server configuration.
It uses the following files:

* :ncs-file:`samples/crypto/psa_tls/prj.conf` - Networking, Mbed TLS heap, record size, and random number configuration.
* :ncs-file:`samples/crypto/psa_tls/overlays/tls_1_2_ecdsa.conf` - TLS 1.2 with ECDSA certificates and the cipher suites to enable.
* :ncs-file:`samples/crypto/psa_tls/overlays/tls_1_3_ecdsa.conf` - TLS 1.3 with ECDSA certificates, key exchange modes, and cipher suites.
* :ncs-file:`samples/crypto/psa_tls/overlays/dtls.conf` - DTLS.
* :ncs-file:`samples/crypto/psa_tls/overlays/client.conf` and :ncs-file:`samples/crypto/psa_tls/overlays/server.conf` - Client and server role.

To adapt the configuration to your application, start from these files and keep only the cipher suites that your peers need.

Common configuration options
****************************

The following table lists the options that most applications adjust.

.. list-table::
   :header-rows: 1
   :widths: auto

   * - Kconfig option
     - Purpose
     - Impact
   * - :kconfig:option:`CONFIG_MBEDTLS_SSL_CLI_C`, :kconfig:option:`CONFIG_MBEDTLS_SSL_SRV_C`
     - TLS client and server support.
     - Both are enabled by default.
       Disable the one you do not use to save flash memory.
   * - :kconfig:option:`CONFIG_MBEDTLS_ENABLE_HEAP`, :kconfig:option:`CONFIG_MBEDTLS_HEAP_SIZE`
     - Dedicated heap shared by Mbed TLS and PSA Crypto.
     - Size it for your workload.
       For more information, see :ref:`nrf_security_heap_config`.
   * - :kconfig:option:`CONFIG_MBEDTLS_SSL_IN_CONTENT_LEN`, :kconfig:option:`CONFIG_MBEDTLS_SSL_OUT_CONTENT_LEN`
     - Maximum size of incoming and outgoing TLS records.
     - Lower values reduce RAM use, but the peer must not send larger records.
       TLS sockets tell the peer about the limit through the maximum fragment length extension when :kconfig:option:`CONFIG_NET_SOCKETS_TLS_SET_MAX_FRAGMENT_LENGTH` is enabled.
   * - :kconfig:option:`CONFIG_MBEDTLS_SSL_KEEP_PEER_CERTIFICATE`
     - Keeps the peer certificate after the handshake.
     - Disable it to reduce RAM use if the application does not read the peer certificate.
   * - :kconfig:option:`CONFIG_MBEDTLS_X509_REMOVE_INFO`
     - Removes the functions that print certificate information.
     - Saves several kilobytes of flash memory.
   * - :kconfig:option:`CONFIG_MBEDTLS_SSL_CACHE_C`, :kconfig:option:`CONFIG_MBEDTLS_SSL_SESSION_TICKETS`
     - Session resumption through a server-side session cache or RFC 5077 session tickets.
     - Increases RAM use.
       Shortens repeated handshakes.
   * - :kconfig:option:`CONFIG_MBEDTLS_SSL_MAX_FRAGMENT_LENGTH`
     - Support for the RFC 6066 maximum fragment length extension.
     - Lets a peer negotiate smaller records.
   * - :kconfig:option:`CONFIG_MBEDTLS_SSL_SERVER_NAME_INDICATION`
     - Server name indication.
     - Lets a client name the host it connects to.
       Required to connect to servers that host several certificates behind one address.
   * - :kconfig:option:`CONFIG_MBEDTLS_DEBUG`
     - Mbed TLS debug messages.
     - Increases code size.
       Use it to diagnose handshake failures.
