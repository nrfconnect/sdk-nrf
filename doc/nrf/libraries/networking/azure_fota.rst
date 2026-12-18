.. _lib_azure_fota:

Azure FOTA
##########

.. contents::
   :local:
   :depth: 2

Overview
********

The Azure firmware over-the-air (Azure FOTA) library provides a way to parse `Azure IoT Hub device twin messages`_ to obtain firmware upgrade information and perform FOTA downloads.
The :ref:`lib_azure_iot_hub` library handles these updates automatically when Azure FOTA is enabled.

An update follows these steps:

1. The cloud application adds a :ref:`firmware object <lib_azure_fota_firmware_object>` to the desired properties of the device twin.
#. Azure FOTA checks the job ID against the last reported job and compares the requested version with the running version.
#. For a new job with a different version, Azure FOTA starts the download through :ref:`lib_fota_download`.
#. Azure FOTA includes status reports in its events.
   The Azure IoT Hub library or your application sends the reports to the reported properties of the device twin.
#. When the download completes, Azure FOTA issues :c:enumerator:`AZURE_FOTA_EVT_DONE`.
   The application reboots the device to apply the update.

Implementation
==============

The JSON format and content used in this library are based on the recommendations in `Azure Firmware Over The Air (FOTA)`_.

.. _lib_azure_fota_firmware_object:

Firmware object
---------------

To start a FOTA update, add a ``firmware`` object to the *desired* properties of the device twin, as shown in the following example:

.. parsed-literal::
   :class: highlight

   {
       "firmware": {
           "fwVersion": "0.0.2-dev",
           "jobId": "ca186d4b-4171-4209-a49d-700c35567d1d",
           "fwLocation": {
               "host": "<storage_account>.blob.core.windows.net",
               "path": "<container>/<blob>?<sas_token>"
           },
           "fwFragmentSize": 1800
       }
   }

The object has the following fields:

``fwVersion``
   The version of the update image, which is the value of the :kconfig:option:`CONFIG_AZURE_FOTA_APP_VERSION` Kconfig option in the update image.
   The library downloads and applies the image only if this version is different from the current firmware version.
   The length must be less than the value of the :kconfig:option:`CONFIG_AZURE_FOTA_VERSION_MAX_LEN` Kconfig option.

``jobId``
   A unique ID of the update, for example, a UUID (RFC 4122).
   Use a new job ID for each update, because the library does not start a job with a job ID that it has already attempted.
   The length must be less than the value of the :kconfig:option:`CONFIG_AZURE_FOTA_JOB_ID_MAX_LEN` Kconfig option.

``fwLocation.host``
   The host name of the file server, without ``https://``.
   For Azure Blob Storage, the host name is ``<storage_account>.blob.core.windows.net``.
   The length must be less than the value of the :kconfig:option:`CONFIG_DOWNLOADER_MAX_HOSTNAME_SIZE` Kconfig option.

``fwLocation.path``
   The path of the file on the server, without a leading ``/``.
   The device downloads the file without authentication, so the file must allow anonymous read access, or the path must include a shared access signature (SAS).
   For a blob in a private Azure Blob Storage container, create a SAS token with read permission for the blob, as described in `Azure shared access signatures`_.
   The path is then ``<container>/<blob>?<sas_token>``.
   The length must be less than the value of the :kconfig:option:`CONFIG_DOWNLOADER_MAX_FILENAME_SIZE` Kconfig option.

``fwLocation.protocol``
   The library does not use this field.
   To use HTTPS, set :kconfig:option:`CONFIG_AZURE_FOTA_SEC_TAG` to a valid security tag.

``fwFragmentSize``
   The maximum size of the file fragment that the library downloads in each HTTP request.
   This field is required.
   The maximum total fragment sizes are the following:

   * With TLS: 2 KB including the HTTP header
   * Without TLS: 4 KB

   Set ``fwFragmentSize`` to a value lower than the maximum buffer size to leave space for the HTTP header.

Configuration
*************

Enable :kconfig:option:`CONFIG_AZURE_FOTA` to process firmware updates.
This option defaults to ``y`` when :kconfig:option:`CONFIG_AZURE_IOT_HUB` is enabled and the dependencies are met.

Kconfig options
===============

You can configure the following options when using this library:

* :kconfig:option:`CONFIG_AZURE_FOTA_APP_VERSION` - Sets the running firmware version string.
* :kconfig:option:`CONFIG_AZURE_FOTA_APP_VERSION_AUTO` - Generates the version automatically instead of using :kconfig:option:`CONFIG_AZURE_FOTA_APP_VERSION`.
  The version is the output of ``git describe`` in the ``sdk-nrf`` repository, not the application repository.
* :kconfig:option:`CONFIG_AZURE_FOTA_VERSION_MAX_LEN` - Sets the version buffer size, including the terminating null character.
* :kconfig:option:`CONFIG_AZURE_FOTA_JOB_ID_MAX_LEN` - Sets the job ID buffer size, including the terminating null character.
* :kconfig:option:`CONFIG_AZURE_FOTA_TLS` - Sets the default value of :kconfig:option:`CONFIG_AZURE_FOTA_DOWNLOAD_PORT`.
  This option does not select HTTPS.
* :kconfig:option:`CONFIG_AZURE_FOTA_SEC_TAG` - Sets the security tag for TLS credentials.
  Set it to a valid security tag to use HTTPS.
  See :ref:`azure_iot_hub_flash_certs`.
* :kconfig:option:`CONFIG_AZURE_FOTA_DOWNLOAD_PORT` - Defaults to ``443`` when :kconfig:option:`CONFIG_AZURE_FOTA_TLS` is enabled and ``80`` otherwise.
  Azure FOTA does not pass this value to the FOTA download library.

Downloader options
==================

Azure FOTA uses the following :ref:`lib_downloader` options to set the sizes of its host name and path buffers.
It rejects host names and paths that do not fit in these buffers.

* :kconfig:option:`CONFIG_DOWNLOADER_MAX_HOSTNAME_SIZE` - Sets the host name buffer size, including the terminating null character.
* :kconfig:option:`CONFIG_DOWNLOADER_MAX_FILENAME_SIZE` - Sets the file name buffer size, including the terminating null character.

Usage
*****

You can use Azure FOTA with the Azure IoT Hub library or handle device twin messages in your application.

With the Azure IoT Hub library
==============================

The :ref:`lib_azure_iot_hub` library calls :c:func:`azure_fota_init` and requests the device twin after subscribing.
It passes the full twin and desired property updates to :c:func:`azure_fota_msg_process`.
It sends reports on :c:enumerator:`AZURE_IOT_HUB_TOPIC_TWIN_REPORTED` and forwards update events as ``AZURE_IOT_HUB_EVT_FOTA_*`` events.
Reboot the device when your application receives :c:enumerator:`AZURE_IOT_HUB_EVT_FOTA_DONE`.

Without the Azure IoT Hub library
=================================

1. Call :c:func:`azure_fota_init` with your event handler.
#. Request the device twin and pass it and subsequent desired property updates to :c:func:`azure_fota_msg_process`.
   Pass a null-terminated buffer because the function ignores the ``size`` parameter.
#. Check ``event->report`` only for :c:enumerator:`AZURE_FOTA_EVT_REPORT`, :c:enumerator:`AZURE_FOTA_EVT_START`, :c:enumerator:`AZURE_FOTA_EVT_DONE`, and :c:enumerator:`AZURE_FOTA_EVT_ERROR`.
   If the report is not ``NULL``, publish it to the reported properties of the device twin or copy it for later publication.
   The library frees the report when the callback returns.
#. Reboot the device when your event handler receives :c:enumerator:`AZURE_FOTA_EVT_DONE`.

Samples using the library
*************************

The :ref:`azure_iot_hub` sample shows how to use Azure FOTA with the Azure IoT Hub library.

Limitations
***********

* The library is :ref:`experimental <software_maturity>`.
* The server must include the ``Content-Range`` header in responses to HTTP range requests.
  Azure FOTA uses range requests when ``fwFragmentSize`` is greater than ``0``.

Dependencies
************

Azure FOTA uses the following libraries:

* :ref:`lib_fota_download` (:kconfig:option:`CONFIG_FOTA_DOWNLOAD`)
* cJSON (:kconfig:option:`CONFIG_CJSON_LIB`)
* :ref:`lib_azure_iot_hub` (optional)

API documentation
*****************

| Header file: :ncs-file:`/include/net/azure_fota.h`
| Source files: :ncs-file:`/subsys/net/lib/azure_fota/`

.. doxygengroup:: azure_fota
