.. _lib_azure_iot_hub:

Azure IoT Hub
#############

.. contents::
   :local:
   :depth: 2

Overview
********

The Azure IoT Hub library provides an API to connect to an `Azure IoT Hub`_ instance and interact with it.

.. important::
   If the server sends a device-bound message when the device is unavailable for a period of time, for instance while in LTE Power Saving Mode, the server will most likely terminate the TCP connection.
   This will result in additional data traffic as the device has to reconnect to the server, which in turn requires a new TLS handshake and MQTT connection establishment.

Implementation
==============

The library uses :ref:`lib_mqtt_helper` for MQTT over TLS and `Azure SDK for Embedded C`_ for message processing.
For details, see :module_file:`Azure SDK for Embedded C IoT client libraries<azure-sdk-for-c: sdk/docs/iot/README.md>`.

On each connection, the library subscribes to the following topics described in `Azure IoT Hub MQTT protocol support`_:

* ``devices/+/messages/devicebound/#`` for cloud-to-device messages
* ``$iothub/twin/PATCH/properties/desired/#`` for desired property updates
* ``$iothub/twin/res/#`` for device twin responses
* ``$iothub/methods/POST/#`` for direct method requests

Supported features
==================

Your application can use the library to perform the following tasks:

* Send telemetry and receive cloud-to-device messages.
* Synchronize device settings through the device twin.
* Respond to direct method requests.
* Provision devices with `Azure IoT Hub Device Provisioning Service (DPS)`_.
* Download firmware over the air (FOTA) using :ref:`lib_azure_fota`.

.. _prereq_connect_to_azure_iot_hub:

Requirements
************

Before using the library, you must set up Azure IoT Hub and provision the required certificates on the device.

Azure setup
===========

Complete the following steps:

1. :ref:`azure_set_up`
#. :ref:`azure_authenticate`
#. :ref:`azure_create_iot_hub`
#. :ref:`azure_dps_create`
#. :ref:`azure_generating_certificates`
#. :ref:`azure_create_device`
#. :ref:`azure_iot_hub_flash_certs`

.. rst-class:: numbered-step

.. _azure_set_up:

Setting up Azure IoT Hub
------------------------

If you do not have an Azure account, you need to create one.

To get started with testing the Azure IoT Hub, make sure that the following prerequisites are met:

* Install the `Azure CLI`_.
* To use the ``nrfcredstore`` tool, the dependencies in the :ncs-file:`/scripts/requirements-extra.txt` file must be installed.
  Enter the following command in a terminal window to install all the dependencies in the file:

  .. code-block:: console

     pip3 install -r nrf/scripts/requirements-extra.txt

.. rst-class:: numbered-step

.. _azure_authenticate:

Authenticate Azure CLI
----------------------

Authenticate the Azure CLI tool to use your Azure account in the default browser with the following command:

.. code-block:: console

   az login

For other authentication options, see the `Sign in with Azure CLI`_ documentation.

.. rst-class:: numbered-step

.. _azure_create_iot_hub:

Create an IoT Hub
-----------------

1. When creating an IoT Hub, you must create it in a resource group.
   You can create a resource group through Azure's CLI using the following command:

   .. code-block:: console

      az group create --name <resource_name> --location westus

   If you want to use another region than ``westus``, you can acquire a list of the available locations by running the following command:

   .. code-block:: console

      az account list-locations -o table


#. To create an IoT Hub, use the following command, select the resource group you created, and create a unique name for your IoT Hub:

   .. code-block:: console

      az iot hub create --resource-group <resource_name> --name <hub_name> --sku F1 --partition-count 2

   Using ``F1`` as an argument creates a free IoT Hub, which allows you to have only one instance.
   Hence, delete your existing free IoT Hub or change the SKU to ``S1``.

For information on how to set up creating an Azure IoT Hub instance using the Azure portal, see `Creating an Azure IoT Hub instance using the Azure portal`_.

.. rst-class:: numbered-step

.. _azure_dps_create:

Device Provisioning Service (optional)
--------------------------------------

Azure IoT Hub DPS is a helper service for IoT Hub that enables just-in-time provisioning to the right IoT hub without pre-registering each device manually.

The alternative is to register each device manually with the IoT Hub and hard-code the IoT Hub hostname in the device firmware.

When using DPS, make sure to select the DPS tabs in the following sections of this document.

To use DPS, you need to set up an Azure IoT Hub Device Provisioning Service (DPS) instance with the following commands:

* To create the DPS instance::

   az iot dps create --name <dps_name> --resource-group <resource_name>

* To link the IoT Hub to the DPS instance::

   az iot dps linked-hub create --dps-name <dps_name> --hub-name <hub_name> --resource-group <resource_name> --hostname-type device

  .. note::
     DPS then assigns the device endpoint (``<hub_name>.device.azure-devices.net``).
     This endpoint supports TLS 1.3.


.. rst-class:: numbered-step

.. _azure_generating_and_provisioning_certificates:
.. _azure_generating_certificates:

Generating certificates
-----------------------

The connection to the Azure IoT Hub with MQTT is secured using TLS.
To create the device certificate, you need a Certificate Authority (CA) certificate and a private key that is used to sign all of your client certificates.
The CA certificate is uploaded to Azure IoT Hub, so Azure can verify that the device certificate is signed by your CA.
If you do not have a CA certificate, you can purchase one or make a self-signed test CA certificate for testing purposes.

To help generate test CA certificates and handle the device keys and certificates, you can use the :ncs-file:`/scripts/cert_tool.py` Python script.
Either call the script relative from the current working directory or add it to the path.

.. note::
   The :file:`cert_tool.py` Python script has default values for all actions for the input and output file names.
   See the available arguments by running the ``--help`` argument to the script.

Generate test CA certificates
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* To generate the root CA certificate, use the following command:

  .. code-block:: console

     cert_tool.py root_ca

  This command generates a self-signed root CA certificate and private key and saves them to the files :file:`ca/root-ca-cert.pem` and :file:`ca/root-ca-key.pem`.

* To generate the subordinate CA certificate, use the following command:

  .. code-block:: console

     cert_tool.py sub_ca

  This command generates a subordinate CA certificate (signed by the root CA) and private key and saves them to the files :file:`ca/sub-ca-cert.pem` and :file:`ca/sub-ca-key.pem`.

.. _azure_device_provisioning:

Proof of possession
~~~~~~~~~~~~~~~~~~~

To prove possession of the root CA key, you need to sign a verification code using the root CA certificate and upload the resulting certificate to Azure.

With individual enrollment, you need to upload and verify the root CA certificate with the IoT hub.
When using DPS, you need to upload and verify the root CA certificate with the DPS instance.

.. tabs::

   .. tab:: Without DPS

      To perform proof of possession of the root CA key, you can verify the root CA certificate using the following set of commands:

      * To upload root CA certificate::

         az iot hub certificate create --hub-name <hub_name> --name <cert_name> --path ca/root-ca-cert.pem

      * To ask Azure for a verification code (need two output values)::

         az iot hub certificate generate-verification-code --hub-name <hub_name> --name <cert_name> --etag "<etag_from_prev_command>"

      Note down the verification code and etag for later use.

      * To generate a new private key::

         cert_tool.py client_key

      * To Create a CSR with the verification code as common name::

         cert_tool.py csr --common-name <verification_code>

      * To Sign the CSR with the root CA::

         cert_tool.py sign_root

      * To Upload the verification certificate::

         az iot hub certificate verify --hub-name <hub_name> --name <cert_name> --etag "<etag_from_generate_verification_code>" --path certs/client-cert.pem

   .. tab:: With DPS

      Notice that only the root CA certificate is uploaded and validated, but because the subordinate CA certificate is signed by the root CA, it is also trusted by Azure.

      Use the following commands to upload and verify the root CA certificate in Azure DPS:

      * To upload the root CA certificate to the DPS instance::

         az iot dps certificate create --dps-name <dps_name> --resource-group <resource_name> --name <cert_name> --path ca/root-ca-cert.pem

      * To ask Azure for a verification code (need two output values)::

         az iot dps certificate generate-verification-code --dps-name <dps_name> --resource-group <resource_name> --certificate-name <cert_name> --etag "<etag_from_prev_command>"

      Note down the verification code and etag for later use.

      * To generate a new private key::

         cert_tool.py client_key

      * To Create a CSR with the verification code as common name::

         cert_tool.py csr --common-name <verification_code>

      * To Sign the CSR with the root CA::

         cert_tool.py sign_root

      * To Upload the verification certificate::

         az iot dps certificate verify --dps-name <dps_name> --resource-group <resource_name> --certificate-name <cert_name> --etag "<etag_from_generate_verification_code>" --path certs/client-cert.pem

.. _azure_generate_certificates:

Generate and provision device certificates
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The following are the ways to generate and register device certificates:

* The device key and certificate are generated using the :file:`cert_tool.py` script and provisioned to the device.
* The device generates a key and a Certificate Signing Request (CSR).
  This method is more secure because the private key never leaves the device.

.. tabs::

   .. tab:: nRF91: Modem generated private key

      When the private key is generated inside the modem, it is never exposed to the outside world.
      This is more secure than generating a private key using a script.
      By default, the Common Name (CN) of the certificate is set to the device UUID, and the CN is read out by Azure to identify the device during the TLS handshake.
      This allows using the exact same firmware on many devices without hard-coding the device ID into the firmware because the device UUID can be read out at runtime.
      See the :ref:`azure_iot_hub` sample for more information on how to read out the device UUID in the application.

      .. note::
         Generating a key pair on device requires an nRF91 Series device.
         If you are using an nRF9160 DK, modem version v1.3.x or later is required.

      .. important::
         Program the :ref:`at_client_sample` sample to your device before following this guide.

      Complete the following steps to generate a key pair and CSR on the modem, which is then signed using your CA and uploaded to Azure:

      1. Obtain a list of installed keys using the following command:

         .. code-block:: console

            nrfcredstore <serial port> list

         where ``<serial port>`` is the serial port of your device.

      #. Select a security tag that is not yet in use.
         This security tag must match the value set in the :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG` Kconfig option.

      #. Generate a key pair and obtain a CSR using the following command:

         .. code-block:: console

            nrfcredstore <serial port> generate <sec tag> certs/client-csr.der

         |serial_port_sec_tag|

      #. Convert the CSR from DER format to PEM format using the following command:

         .. code-block:: console

            openssl req -inform DER -in certs/client-csr.der -outform PEM -out certs/client-csr.pem

      #. Sign the CSR using the subordinate CA certificate using the following command:

         .. code-block:: console

            cert_tool.py sign

         .. note::
            This process might vary depending on the CA you are using.
            See the documentation for your CA for more information on how to sign a CSR.

      #. Take note of the CN, as it will be required later.

         In case you got the certificate from a CA, you can extract the CN using the following command:

         .. code-block:: console

            openssl x509 -in certs/client-cert.pem -noout -subject

      #. Combine the device certificate and the subordinate CA certificate chain into a single file using the following command:

         .. code-block:: console

            cat certs/client-cert.pem ca/sub-ca-cert.pem > certs/client-cert-chain.pem

         This is necessary for Azure to verify the certificate chain.

      #. Provision the certificate to the modem using the following command:

         .. code-block:: console

            nrfcredstore <serial port> write <sec tag> CLIENT_CERT certs/client-cert-chain.pem

         |serial_port_sec_tag|

   .. tab:: nRF71 and nRF70: Device generated private key

      .. note::
         Generating a key pair on the device with this method is experimental.

      For nRF70 Series, this applies only to devices that are hosted by an nRF53 Series or nRF54 Series SoC.

      Complete the following steps to generate a key pair and CSR on the device, which is then signed using your CA and uploaded to Azure:

      1. Set the following Kconfig options in your application:

         * :kconfig:option:`CONFIG_MQTT_HELPER_CREDENTIALS_KEYGEN` to ``y``
         * :kconfig:option:`CONFIG_TLS_CREDENTIALS_BACKEND_PROTECTED_STORAGE` to ``y``
         * :kconfig:option:`CONFIG_TLS_CREDENTIALS_SHELL_CRED_BUF_SIZE` to ``4096``

         For a description of these options and of how the device stores the key, see :ref:`mqtt_helper_credentials_keygen`.

      #. Build and program your application.

      #. Select the device ID.
         The common name (CN) of the certificate must be the same as the device ID that the sample uses when it connects, or the registration ID when you use DPS.
         See :ref:`DPS configuration <dps_config>` for the options.
         The sample prints the device ID in its log.

      #. Generate a key pair and obtain a CSR using the following command:

         .. code-block:: console

            nrfcredstore <serial port> --cmd-type tls-shell generate <sec tag> certs/client-csr.der --attributes "CN=<device id>"

         |serial_port_sec_tag|
         The sec tag must match the :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG` Kconfig option.

      #. Convert the CSR from DER format to PEM format using the following command:

         .. code-block:: console

            openssl req -inform DER -in certs/client-csr.der -outform PEM -out certs/client-csr.pem

      #. Sign the CSR with the subordinate CA certificate by running the following command:

         .. code-block:: console

            cert_tool.py sign

         .. note::
            This process might vary depending on the CA you are using.
            See the documentation for your CA for more information on how to sign a CSR.

      #. Combine the device certificate and the subordinate CA certificate chain into a single file using the following command:

         .. code-block:: console

            cat certs/client-cert.pem ca/sub-ca-cert.pem > certs/client-cert-chain.pem

         This is necessary for Azure to verify the certificate chain.

      #. Provision the certificate using the following command:

         .. code-block:: console

            nrfcredstore <serial port> --cmd-type tls-shell write <sec tag> CLIENT_CERT certs/client-cert-chain.pem

      To generate a new key pair, first delete the existing one using the following command:

      .. code-block:: console

         nrfcredstore <serial port> --cmd-type tls-shell delete <sec tag> CLIENT_KEY

      |serial_port_sec_tag|
      After you generate a new key pair, the previously issued device certificate no longer matches the key.

   .. tab:: nRF91: Script generated private key

      .. caution::
         When generating the private key on your computer, make sure to keep it secure and not share it with anyone.
         If the private key is compromised, the security of the device is compromised.

      .. important::
         Program the :ref:`at_client_sample` sample to your device before following this guide.

         To obtain a key and certificate generated by the :file:`cert_tool.py` script and to provision them to the modem, complete the following steps:

      1. Generate the key and certificate using the following commands:

         .. code-block:: console

            cert_tool.py client_key
            cert_tool.py csr --common-name <device_id>
            cert_tool.py sign

         This command generates an elliptic curve private key and saves it to the :file:`certs/private-key.pem` file.
         The certificate is saved to the :file:`certs/client-cert.pem` file.

      #. Obtain a list of installed keys using the following command:

         .. code-block:: console

            nrfcredstore <serial port> list

         where ``<serial port>`` corresponds to the serial port of your device.

      #. Select a security tag that is not yet in use.
         This security tag must match the value set in :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG` Kconfig option.

      #. Combine the device certificate and the subordinate CA certificate chain into a single file using the following command:

         .. code-block:: console

            cat certs/client-cert.pem ca/sub-ca-cert.pem > certs/client-cert-chain.pem

         This is necessary for Azure to verify the certificate chain.

      #. Provision the client certificate using the following command:

         .. code-block:: console

            nrfcredstore <serial port> write <sec tag> CLIENT_CERT certs/client-cert-chain.pem

         |serial_port_sec_tag|

      #. Provision the client key using the following command:

         .. code-block:: console

            nrfcredstore <serial port> write <sec tag> CLIENT_KEY certs/private-key.pem

         |serial_port_sec_tag|

   .. tab:: nRF71 and nRF70: Script generated private key

      .. caution::
         When generating the private key on your computer, make sure to keep it secure and not share it with anyone.
         If the private key is compromised, the security of the device is compromised.

      To obtain a key and certificate generated using the :file:`cert_tool.py` script, complete the following steps:

      1. Generate the key and certificate using the following commands:

         .. code-block:: console

            cert_tool.py client_key
            cert_tool.py csr --common-name <device_id>
            cert_tool.py sign

      #. Combine the device certificate and the subordinate CA certificate chain into a single file using the following command:

         .. code-block:: console

            cat certs/client-cert.pem ca/sub-ca-cert.pem > certs/client-cert-chain.pem

         This is necessary for Azure to verify the certificate chain.

      #. Rename client certificates so the chain certificate is flashed:

         .. code-block:: console

            mv certs/client-cert.pem certs/client-cert.pem.bk
            mv certs/client-cert-chain.pem certs/client-cert.pem

      #. Provision the certificates and private key at runtime to the Mbed TLS stack.
         This is achieved by placing the PEM files into a :file:`certs/` subdirectory and ensuring the :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option is enabled.
         Samples have been updated to read the standard PEM files, so the PEM files need not be converted to string format anymore.

         For more information, refer to the :ref:`azure_iot_hub` sample as well as the :kconfig:option:`CONFIG_MQTT_HELPER_CERTIFICATES_FOLDER` Kconfig option.

.. rst-class:: numbered-step

.. _azure_create_device:

Register a device in Azure IoT Hub
----------------------------------

.. tabs::

   .. tab:: Without DPS

      .. important::
         The device ID must match the CN of the certificate.

      To register a new device in your IoT hub, use the following command:

      .. code-block:: console

         az iot hub device-identity create -n <iothub_name> -d <device_id> --am x509_ca

   .. tab:: With DPS

      There are many ways to configure DPS.
      Attestation using the subordinate CA certificate is one of them and has the benefit of not having to register each device manually with the IoT Hub.
      As long as the device certificate is signed by a CA certificate that has been signed by a verified root CA certificate, the device can be onboarded to the IoT Hub.
      Because the subordinate CA certificate is signed by the root CA certificate, it is trusted by Azure and can be used for device attestation.
      For other DPS configurations, see the `Azure IoT Hub Device Provisioning Service (DPS)`_ documentation.

      To create an enrollment group using the subordinate CA certificate for attestation, use the following command:

      .. code-block:: console

         az iot dps enrollment-group create --dps-name <dps_name> --resource-group <resource_name> --enrollment-id <enrollment_name> --certificate-path ca/sub-ca-cert.pem --provisioning-status enabled --iot-hubs <iothub_url> --allocation-policy static

.. rst-class:: numbered-step

.. _azure_iot_hub_flash_certs:

Provision root CA certificates
------------------------------

The Azure IoT Hub library requires provisioning of the following certificates and a private key for a successful TLS connection:

1. `DigiCert Global Root G2`_ and `DigiCert Global Root G3`_ - The root CA certificates used to verify the server's certificate chain while connecting.
#. Device certificate - Generated by the procedures described in :ref:`azure_generate_certificates`, used by Azure IoT Hub to authenticate the device.
#. Private key of the device.


To provision the certificates, use any of the following methods, depending on the DK you are using.

.. tabs::

   .. tab:: nRF91: ``nrfcredstore``

      .. important::
         Program the :ref:`at_client_sample` sample to your device before following this guide and make sure you have ``nrfcredstore`` installed.

      1. Obtain a list of installed keys using the following command:

         .. code-block:: console

            nrfcredstore <serial port> list

         where ``<serial port>`` is the serial port of your device.

      #. After downloading the server root CA certificates, provision them by running the following commands:

         .. code-block:: console

            nrfcredstore <serial port> write <sec tag> ROOT_CA_CERT DigiCertGlobalRootG2.crt.pem
            nrfcredstore <serial port> write <secondary sec tag> ROOT_CA_CERT DigiCertGlobalRootG3.crt.pem


   .. tab:: nRF91: nRF connect for Desktop

      .. include:: /includes/cert-flashing.txt

      In the step where you copy the server root certificate, use the `DigiCert Global Root G2`_ certificate.
      Then, provision the `DigiCert Global Root G3`_ certificate the same way under a second security tag.
      Leave the other entries empty for this tag.

   .. tab:: nRF71 and nRF70: root CA through shell

         For nRF70 Series, this applies only to devices that are hosted by an nRF53 Series or nRF54 Series SoC.

         When the private key is generated on the device, provision the root CA certificates with the following commands:

         .. code-block:: console

            nrfcredstore <serial port> --cmd-type tls-shell write <sec tag> ROOT_CA_CERT DigiCertGlobalRootG2.crt.pem
            nrfcredstore <serial port> --cmd-type tls-shell write <secondary sec tag> ROOT_CA_CERT DigiCertGlobalRootG3.crt.pem

   .. tab:: nRF71 and nRF70: hard-coded credentials

         Provision the certificates and private key at runtime to the Mbed TLS stack.
         This is achieved by placing the PEM files into a :file:`certs/` subdirectory and ensuring the :kconfig:option:`CONFIG_MQTT_HELPER_PROVISION_CERTIFICATES` Kconfig option is enabled.
         Save the :file:`DigiCertGlobalRootG2.crt.pem` file as :file:`certs/ca-cert.pem` and the :file:`DigiCertGlobalRootG3.crt.pem` file as :file:`certs/ca-cert-2.pem`.
         For more information, refer to the :ref:`azure_iot_hub` sample as well as the :kconfig:option:`CONFIG_MQTT_HELPER_CERTIFICATES_FOLDER` Kconfig option.

         The :file:`certs/ca-cert.pem` file is provisioned to the security tag set by the :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG` Kconfig option.
         The :file:`certs/ca-cert-2.pem` file is provisioned to the security tag set by the :kconfig:option:`CONFIG_MQTT_HELPER_SECONDARY_SEC_TAG` Kconfig option.

In the commands, ``<sec tag>`` is the security tag for DigiCert Global Root G2, and ``<secondary sec tag>`` is the security tag for DigiCert Global Root G3.
They must match the :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG` and :kconfig:option:`CONFIG_MQTT_HELPER_SECONDARY_SEC_TAG` Kconfig options, respectively.

Configuration
*************

You can configure the library to connect to Azure IoT Hub with or without using DPS.
For both methods, you need to set the device ID, or registration ID, and the security tag used to store the certificates.

Enabling the library
====================

Complete these steps for both methods:

1. Set the :kconfig:option:`CONFIG_AZURE_IOT_HUB` Kconfig option to ``y`` to enable the Azure IoT Hub library.
#. Set the :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG` Kconfig option to the security tag used while :ref:`provisioning root CA certificates <azure_iot_hub_flash_certs>`.
#. Set the :kconfig:option:`CONFIG_MQTT_HELPER_SECONDARY_SEC_TAG` Kconfig option to the security tag of the DigiCert Global Root G3 certificate.

.. _dps_config:

.. tabs::

   .. tab:: Without DPS

      To connect to Azure IoT Hub without using DPS, complete the following minimum required configuration:

      1. To retrieve your IoT Hub hostname, run the following command:

         .. code-block:: console

            az iot hub show --name <hub_name> --query "properties.deviceHostName"

         .. note::
            The ``properties.deviceHostName`` property returns the device endpoint, which supports TLS 1.3.
            The ``properties.hostName`` property returns the classic endpoint, which supports only TLS 1.2.

      #. Configure the :kconfig:option:`CONFIG_AZURE_IOT_HUB_HOSTNAME` Kconfig option to the returned address.

         You can also set the host name at runtime.

   .. tab:: Using DPS

      To connect to Azure IoT Hub using DPS, set the :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_ID_SCOPE` Kconfig option to the ``ID Scope`` for your DPS instance by running the following command:

      .. code-block:: console

         az iot dps show --name <dps_name> --query "properties.idScope"

      Alternatively, you can set the ID scope at runtime using the :ref:`azure_iot_hub_dps_api`.

Device ID and registration ID
=============================

The device ID is used to identify the device in the Azure IoT Hub.
Registration ID is used to identify the device on the DPS server.
The :ref:`azure_iot_hub` sample uses the device ID as the registration ID when registering with the DPS server.

For testing on one device, you can manually configure the device ID with the :kconfig:option:`CONFIG_AZURE_IOT_HUB_DEVICE_ID` Kconfig option.

When running the same firmware on multiple devices, it is not practical to hard-code the registration ID.
Instead, enable the use of a unique hardware identifier, such as the device UUID, as the registration ID.
The hardware identifier of the device needs to match the CN in the certificate on the device.

.. note::
   When using hardware identifiers in the :ref:`azure_iot_hub` sample, set the :kconfig:option:`CONFIG_AZURE_IOT_HUB_SAMPLE_DEVICE_ID_USE_HW_ID` Kconfig option to ``y``.

.. tabs::

   .. tab:: nRF91: Device UUID

      .. code-block:: none

         CONFIG_MODEM_JWT=y
         CONFIG_HW_ID_LIBRARY_SOURCE_UUID=y

   .. tab:: nRF91: Device IMEI

      .. code-block:: none

         CONFIG_HW_ID_LIBRARY_SOURCE_IMEI=y

   .. tab:: nRF70: Network MAC address

      .. code-block:: none

         CONFIG_HW_ID_LIBRARY_SOURCE_NET_MAC=y

You can also set the device ID at runtime by populating the ``device_id`` member of the :c:struct:`azure_iot_hub_config` structure passed to the :c:func:`azure_iot_hub_connect` function when connecting.
If DPS support is disabled and ``device_id.size`` is zero, the library uses :kconfig:option:`CONFIG_AZURE_IOT_HUB_DEVICE_ID`.

Kconfig options
===============

You can configure the following options when using this library:

* :kconfig:option:`CONFIG_AZURE_IOT_HUB_HOSTNAME` - Sets the Azure IoT Hub host name.
  You can also provide the host name at runtime.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DEVICE_ID` - Configures the device ID.
  You can also set the device ID at runtime.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_USER_NAME_BUF_SIZE` - Sets the user name buffer size.
  You can adjust the buffer size to reduce stack usage if you know the approximate size of your device ID.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_AUTO_DEVICE_TWIN_REQUEST` - Automatically requests the device twin upon connection to an IoT Hub.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_TOPIC_MAX_LEN` - Sets the maximum topic length.
  The topic buffers are allocated on the stack.
  You may have to adjust this option to match the length of your device ID.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_MSG_PROPERTY_RECV_MAX_COUNT` - Sets the maximum number of message properties that can be parsed from an incoming message's topic.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_MSG_PROPERTY_BUFFER_SIZE` - Sets the size of the internal buffer for outgoing message properties.
  You can adjust the buffer size to control stack usage.

Use the following options of the :ref:`lib_mqtt_helper` library to configure MQTT:

* :kconfig:option:`CONFIG_MQTT_HELPER_SEND_TIMEOUT` - Enables timeout when sending data to an IoT Hub.
* :kconfig:option:`CONFIG_MQTT_HELPER_SEND_TIMEOUT_SEC` - Sets the send timeout value (in seconds) to use when sending data.
* :kconfig:option:`CONFIG_MQTT_HELPER_SEC_TAG` - Sets the security tag where the Azure IoT Hub certificates are stored.
* :kconfig:option:`CONFIG_MQTT_HELPER_SECONDARY_SEC_TAG` - Sets the security tag where the DigiCert Global Root G3 certificate is stored.
* :kconfig:option:`CONFIG_MQTT_HELPER_PORT` - Sets the TCP port number to connect to.
* :kconfig:option:`CONFIG_MQTT_HELPER_RX_TX_BUFFER_SIZE` - Sets the size of the MQTT RX and TX buffer that limits the message size, excluding the payload size.
* :kconfig:option:`CONFIG_MQTT_HELPER_PAYLOAD_BUFFER_LEN` - Sets the MQTT payload buffer size.
* :kconfig:option:`CONFIG_MQTT_HELPER_STACK_SIZE` - Sets the stack size for the internal thread in the library.
* :kconfig:option:`CONFIG_MQTT_HELPER_NATIVE_TLS` - Configures the socket to be native for TLS instead of offloading TLS operations to the modem.

Use the following options to configure DPS:

* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS` - Enables Azure IoT Hub DPS.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_TIMEOUT_SEC` - Sets the DPS timeout in seconds.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_HOSTNAME` - Sets the host name of the DPS server.
  Do not change this unless you have configured DPS to use a different host name.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_REG_ID` - Sets the registration ID to use in the registration request to DPS.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_HOSTNAME_MAX_LEN` - Sets the maximum length of the assigned host name received from DPS.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_DEVICE_ID_MAX_LEN` - Sets the maximum length of the assigned device ID received from DPS.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_TOPIC_BUFFER_SIZE` - Sets the size of the internal topic buffers in the DPS library.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_USER_NAME_BUFFER_SIZE` - Sets the user name buffer size.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_ID_SCOPE` - Sets the Azure IoT Hub DPS ID scope that is used while provisioning the device.
* :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_OPERATION_ID_BUFFER_SIZE` - Sets the size of the operation ID buffer.
  DPS sends the operation ID during registration.

Usage
*****

The application receives connection and message events through a single event handler.

Initialization and connection
=============================

Pass your event handler to :c:func:`azure_iot_hub_init`.
After initialization succeeds, call :c:func:`azure_iot_hub_connect`.

If :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS` is disabled, pass ``NULL`` to use :kconfig:option:`CONFIG_AZURE_IOT_HUB_HOSTNAME` and :kconfig:option:`CONFIG_AZURE_IOT_HUB_DEVICE_ID`.
To override either value at runtime, pass a :c:struct:`azure_iot_hub_config` with the corresponding buffer and size.

If :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS` is enabled, pass a :c:struct:`azure_iot_hub_config` and choose how to connect:

* To provision the device during connection, set ``use_dps`` to ``true``.
  The library uses the device ID you provide as the registration ID, or :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_REG_ID` if you omit it.
  The library uses :kconfig:option:`CONFIG_AZURE_IOT_HUB_DPS_ID_SCOPE` as the ID scope and connects to the assigned hub after provisioning.
* To connect directly, set ``use_dps`` to ``false`` and provide both the assigned host name and device ID.

Event handling
==============

The :c:enumerator:`AZURE_IOT_HUB_EVT_CONNECTED` event indicates that the MQTT connection is established.
Wait for :c:enumerator:`AZURE_IOT_HUB_EVT_READY` before sending data so that the subscriptions are in place.
The handler also receives messages, device twin data, and direct method requests.
For all event types, see :c:enum:`azure_iot_hub_evt_type`.

Sending and receiving data
==========================

Use :c:func:`azure_iot_hub_send` to publish telemetry on the device-to-cloud topic.
The following example sends a temperature reading:

.. code-block:: c

   static int send_temperature(void)
   {
      static char payload[] = "{\"temperature\":21}";
      struct azure_iot_hub_msg msg = {
         .topic.type = AZURE_IOT_HUB_TOPIC_EVENT,
         .payload.ptr = payload,
         .payload.size = sizeof(payload) - 1,
      };

      return azure_iot_hub_send(&msg);
   }

Read incoming cloud-to-device messages from ``evt->data.msg.payload`` when the handler receives :c:enumerator:`AZURE_IOT_HUB_EVT_DATA_RECEIVED`.
For details, see the :ref:`azure_iot_hub_api` section.

.. _lib_azure_iot_hub_message_delivery:

Handling message delivery
=========================

The library sends and receives all messages through the :ref:`lib_mqtt_helper` library.
The rules described in the :ref:`lib_mqtt_helper_receiving` and :ref:`lib_mqtt_helper_publishing` sections therefore apply to all messages, including device twin messages and direct method requests.
This section describes how these rules appear in the API of this library.

The library reports a received message with the :c:enumerator:`AZURE_IOT_HUB_EVT_DATA_RECEIVED`, :c:enumerator:`AZURE_IOT_HUB_EVT_TWIN_RECEIVED`, :c:enumerator:`AZURE_IOT_HUB_EVT_TWIN_DESIRED_RECEIVED`, or :c:enumerator:`AZURE_IOT_HUB_EVT_DIRECT_METHOD` event, depending on the topic.
These events do not contain the message ID, so a QoS 1 message that the IoT hub delivers more than once is reported again as a new message.
If a message is too large for the payload buffer, the library reports the :c:enumerator:`AZURE_IOT_HUB_EVT_ERROR_MSG_SIZE` event.

When the IoT hub acknowledges a QoS 1 message, the library reports the :c:enumerator:`AZURE_IOT_HUB_EVT_PUBACK` event with the message ID.
To match this event to a message, set the ``message_id`` field of the :c:struct:`azure_iot_hub_msg` structure to a unique, non-zero value.
Do this before you call the :c:func:`azure_iot_hub_send` function.
If the field is ``0``, the library assigns an ID itself and does not return it to the application.

The :c:enumerator:`AZURE_IOT_HUB_EVT_CONNECTED` event does not report if the IoT hub resumed the previous session.
After a reconnect, resend each unacknowledged QoS 1 message with the :c:func:`azure_iot_hub_send` function.
Use the original message ID, and set the ``dup_flag`` field of the :c:struct:`azure_iot_hub_msg` structure to ``1``.


Device twin
===========

The library requests the device twin after subscribing if either :kconfig:option:`CONFIG_AZURE_IOT_HUB_AUTO_DEVICE_TWIN_REQUEST` or :kconfig:option:`CONFIG_AZURE_FOTA` is enabled.
To request it manually, call :c:func:`azure_iot_hub_send` with :c:enumerator:`AZURE_IOT_HUB_TOPIC_TWIN_REQUEST`.
The handler receives the full twin in :c:enumerator:`AZURE_IOT_HUB_EVT_TWIN_RECEIVED` and subsequent desired property changes in :c:enumerator:`AZURE_IOT_HUB_EVT_TWIN_DESIRED_RECEIVED`.

After applying a change, send the updated reported properties as JSON on :c:enumerator:`AZURE_IOT_HUB_TOPIC_TWIN_REPORTED`.
The library reports the outcome through :c:enumerator:`AZURE_IOT_HUB_EVT_TWIN_RESULT_SUCCESS` or :c:enumerator:`AZURE_IOT_HUB_EVT_TWIN_RESULT_FAIL`.

Direct methods
==============

The :c:enumerator:`AZURE_IOT_HUB_EVT_DIRECT_METHOD` event carries the method name, payload, and request ID.
Call :c:func:`azure_iot_hub_method_respond` with the same request ID and the result.

Disconnection
=============

Call :c:func:`azure_iot_hub_disconnect` to close the connection.
The handler receives :c:enumerator:`AZURE_IOT_HUB_EVT_DISCONNECTED` when the connection closes.

Device provisioning
===================

To specify a separate registration ID or a runtime ID scope, use the :ref:`azure_iot_hub_dps_api` before connecting:

1. Call :c:func:`azure_iot_hub_dps_init` with your registration status handler and configuration.
   Keep the configuration buffers unchanged until provisioning finishes.
#. Call :c:func:`azure_iot_hub_dps_start`.
   If the function returns ``0``, wait for the registration result.
   If it returns ``-EALREADY`` and :c:func:`azure_iot_hub_dps_hostname_get` succeeds, the device has a stored assignment and you can skip the wait.
   Continue when the registration status handler receives :c:enumerator:`AZURE_IOT_HUB_DPS_REG_STATUS_ASSIGNED`.
   When the handler receives :c:enumerator:`AZURE_IOT_HUB_DPS_REG_STATUS_FAILED`, stop waiting and handle the error.
#. Retrieve the assignment with :c:func:`azure_iot_hub_dps_hostname_get` and :c:func:`azure_iot_hub_dps_device_id_get`.
#. Pass the host name and device ID to :c:func:`azure_iot_hub_connect` with ``use_dps`` set to ``false``.

DPS stores the assignment through the Settings subsystem (:kconfig:option:`CONFIG_SETTINGS`) so it survives resets and power loss.
To delete one value, call :c:func:`azure_iot_hub_dps_hostname_delete` or :c:func:`azure_iot_hub_dps_device_id_delete`.
To register again, call :c:func:`azure_iot_hub_dps_reset` to erase both values, then initialize and start DPS again.

Firmware updates
================

For information about firmware updates, see :ref:`lib_azure_fota`.

Samples using the library
*************************

The :ref:`azure_iot_hub` sample shows how to connect a device and exchange messages.

Limitations
***********

* The library is :ref:`experimental <software_maturity>`.
* Call :c:func:`azure_iot_hub_init` only once.
* The :c:func:`azure_iot_hub_connect` function blocks during provisioning and the TLS handshake, which can take several seconds.
* The library does not support persistent MQTT sessions.

Dependencies
************

The Azure IoT Hub library uses the following dependencies:

* `Azure SDK for Embedded C`_ (``CONFIG_AZURE_SDK``)
* :ref:`lib_mqtt_helper` (:kconfig:option:`CONFIG_MQTT_HELPER`)
* MQTT over TLS (:kconfig:option:`CONFIG_MQTT_LIB_TLS`)
* :ref:`lib_azure_fota` (optional)

DPS has the following additional dependencies:

* Settings (:kconfig:option:`CONFIG_SETTINGS`) - Required by DPS.
* cJSON (:kconfig:option:`CONFIG_CJSON_LIB`) - Selected by DPS.

API documentation
*****************

The library provides separate APIs for hub communication and provisioning.

.. _azure_iot_hub_api:

Azure IoT Hub API
=================

| Header file: :ncs-file:`/include/net/azure_iot_hub.h`
| Source files: :ncs-file:`/subsys/net/lib/azure_iot_hub/src/azure_iot_hub.c`

.. doxygengroup:: azure_iot_hub

.. _azure_iot_hub_dps_api:

Azure IoT Hub DPS API
=====================

| Header file: :ncs-file:`/include/net/azure_iot_hub_dps.h`
| Source files: :ncs-file:`/subsys/net/lib/azure_iot_hub/src/azure_iot_hub_dps.c`

.. doxygengroup:: azure_iot_hub_dps
