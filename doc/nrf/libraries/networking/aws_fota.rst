.. _lib_aws_fota:

AWS FOTA
########

.. contents::
   :local:
   :depth: 2

The Amazon Web Services firmware over-the-air (AWS FOTA) library manages firmware updates for devices connected to AWS IoT Core.

Overview
********

The library uses :ref:`lib_aws_jobs` and :ref:`lib_fota_download` to update device firmware.
The :ref:`lib_aws_iot` library integrates AWS FOTA when you enable :kconfig:option:`CONFIG_AWS_FOTA`.

For more information about AWS IoT Core, see the `AWS IoT Developer Guide`_.

.. _aws_fota_implementation:

Implementation
==============

AWS FOTA uses the MQTT client's existing connection to AWS IoT Core.
The client uses certificates and `TLS`_ to secure MQTT messages.
When an update is available, AWS FOTA receives a job notification and downloads the image over HTTP or HTTPS from the location in the job document.
The available updates depend on the enabled DFU targets.
AWS FOTA supports application images, delta and full modem images, and custom images.

The following sequence diagram shows how a firmware over-the-air update is implemented through the use of `AWS IoT MQTT`_, `AWS IoT jobs`_, and `AWS Simple Storage Service (S3)`_.

.. figure:: images/aws_fota_dfu_sequence.svg
   :alt: AWS FOTA sequence diagram for doing FOTA through AWS jobs

   AWS Firmware Over-the-Air

.. note::
   Other devices that are connected to the same AWS MQTT broker receive the same messages if the following conditions are met:

   * The other device has valid (but different) certificates that use the same AWS IoT policy as the original device.
   * The other device is subscribed to the same MQTT topic as the original device.

.. _aws_iot_jobs:

AWS IoT jobs
============

The implementation uses a job document like the following (where *protocol* is either ``http`` or ``https``, *bucket_name* is the name of your bucket and *file_name* is the name of your file) for passing information from `AWS IoT jobs`_ to the device:

.. parsed-literal::
   :class: highlight

   {
     "operation": "app_fw_update",
     "fwversion": "v1.0.2",
     "size": 181124,
     "location": {
       "protocol": "*protocol*",
       "host": "*bucket_name*.amazonaws.com",
       "path": "*file_name*.bin"
      }
   }

Alternatively, to use a single URL, a document like the following can be used:

.. parsed-literal::
   :class: highlight

   {
     "operation": "app_fw_update",
     "fwversion": "v1.0.2",
     "size": 181124,
     "location": {
       "url": "*url*"
      }
   }

For information on how to use presigned AWS S3 URLs, refer to `AWS IoT Developer Guide: Managing Jobs`_.

.. _aws_fota_requirements:

Requirements
************

The library requires an `AWS account`_ with access to Simple Storage Service (S3) and the IoT Core service.

If you use HTTPS to download the firmware, you must provision the CA certificate of the firmware host in a security tag.
Set the :kconfig:option:`CONFIG_AWS_FOTA_DOWNLOAD_SECURITY_TAG` Kconfig option to this security tag.
If you do not set the option, the update job fails with the ``NO_SEC_TAG`` error.

The library uses the security tag only to verify the server.
The download does not require a client certificate or a private key.
The firmware URL, for example, a presigned Amazon S3 URL, authorizes the download (see :ref:`aws_iot_jobs`).

You can use the same security tag as for the MQTT connection if its CA certificate also validates the firmware host.
Otherwise, provision a separate security tag that contains the required CA certificate.

Configuration
*************

Enable AWS FOTA and configure the download settings for your firmware host.

Enabling the library
====================

Set :kconfig:option:`CONFIG_FOTA_DOWNLOAD` to ``y`` to enable firmware downloads.
On supported boards, :kconfig:option:`CONFIG_AWS_FOTA` defaults to ``y`` when both :kconfig:option:`CONFIG_FOTA_DOWNLOAD` and :kconfig:option:`CONFIG_AWS_IOT` are enabled.
If you do not use the AWS IoT library, set :kconfig:option:`CONFIG_AWS_FOTA` to ``y`` explicitly.

Kconfig options
===============

The following options control job messages and HTTPS downloads:

* :kconfig:option:`CONFIG_AWS_FOTA_PAYLOAD_SIZE` - Sets the maximum payload size for AWS IoT job messages.
  The default value is large enough for a job with a typical presigned URL.
* :kconfig:option:`CONFIG_AWS_FOTA_DOWNLOAD_SECURITY_TAG` - Sets the security tag to be used in case of HTTPS downloads.

Additionally, configure the :ref:`lib_downloader` library:

* :kconfig:option:`CONFIG_DOWNLOADER_MAX_HOSTNAME_SIZE` - Sets the maximum length of the host name for the library.
* :kconfig:option:`CONFIG_DOWNLOADER_MAX_FILENAME_SIZE` - Sets the maximum length of the file name for the library.

Usage
*****

Use AWS FOTA through the AWS IoT library or integrate it with your own MQTT client.

Using the AWS IoT library
=========================

The AWS IoT library initializes AWS FOTA and forwards MQTT events to it.
Your application receives ``AWS_IOT_EVT_FOTA_*`` events through the AWS IoT event handler and does not need to call AWS FOTA functions directly.
On :c:enumerator:`AWS_IOT_EVT_FOTA_DONE`, check ``data.image`` to determine how to apply the update.

Using your own MQTT client
==========================

1. Call :c:func:`aws_fota_init` with your FOTA event handler before connecting to the broker.
#. Forward MQTT events to :c:func:`aws_fota_mqtt_evt_handler` from your MQTT callback, starting with the connection acknowledgment.
   Check the return value for each event:

   * ``0`` - Skip further processing of the event.
     AWS FOTA has already read the job message payload.
     For QoS 1 job messages, it has also sent a PUBACK.
   * ``1`` - Handle the event in your application.
   * A negative value - Handle the error.

#. On :c:enumerator:`AWS_FOTA_EVT_DONE`, check the ``image`` field of the event.

.. _aws_fota_creating_job:

Creating a FOTA job
===================

#. Go to `AWS S3 console`_ and sign in.
#. Click :guilabel:`Create bucket` and select a name.
#. Clear the :guilabel:`Block all public access` checkbox under the *Block Public Access settings for this bucket* label.
#. Scroll down and click :guilabel:`Create bucket`.
#. Click the newly created bucket, select :guilabel:`Permissions` and insert the following permissive policy under *Bucket Policy*:

   .. parsed-literal::
      :class: highlight

      {    "Version": "2012-10-17",
           "Statement": [
               {
                   "Effect": "Allow",
                   "Principal": "*",
                   "Action": "s3:GetObject",
                   "Resource": "arn:aws:s3:::*bucket_name*/\*"
               }
            ]
      }

   Replace the *bucket_name* with the name of your bucket.

   .. note::
      The policy example is only intended for development environments.
      AWS best practices recommends that the **principal** is specified in the Bucket Policy to prevent anonymous users from accessing S3.
      For more information, refer to the example policies listed in `AWS IoT Core policy examples`_ and `Security best practices in AWS IoT Core`_.

#. Click :guilabel:`Objects` to go back to the bucket.
#. Click :guilabel:`Upload` and :guilabel:`Add files`.
#. Select the file :file:`build/<app_name>/zephyr/zephyr.signed.bin` (located in the :file:`zephyr` subfolder of your build directory).
#. Click :guilabel:`Upload` and then :guilabel:`Close`.
#. Select the uploaded firmware image and copy its *Object URL*.
#. Create a text file for the job document using the following example.
   Replace the following placeholders:

   * *protocol* with either ``http`` or ``https``.
   * *host_url* with only the host name from the *Object URL* (for example, ``examplebucket.s3.eu-central-1.amazonaws.com``).
   * *file_path* with the path and file name of the image in the bucket (for example, :file:`zephyr.signed.bin`).

   .. parsed-literal::
      :class: highlight

      {
        "operation": "app_fw_update",
        "fwversion": "v1.0.2",
        "size": 181124,
        "location": {
          "protocol": "*protocol*",
          "host": "*host_url*",
          "path": "*file_path*"
         }
      }

   To use a single URL, such as when using presigned AWS S3 URLs, see :ref:`aws_iot_jobs`.
   See `AWS IoT Developer Guide: Jobs`_ for more information about AWS jobs.
#. In the `AWS S3 console`_, select the bucket, click :guilabel:`Upload`, and upload your job document.
   You now have two files in your bucket, the uploaded image and the job document.
#. Log in to the `AWS IoT console`_.
#. Go to :guilabel:`Manage` -> :guilabel:`Remote actions` -> :guilabel:`Jobs`, and select :guilabel:`Create job`.
#. Click :guilabel:`Create custom job`, enter a unique job name and select your *Thing*.
#. Click :guilabel:`Browse S3` and locate the job document.
#. Click :guilabel:`Next`.
#. Select :guilabel:`Snapshot` under *Job run type*.
#. Click the :guilabel:`Submit` button.

After the job has been submitted, the device picks up the job automatically.
This can take several minutes.
Check the job status in the AWS IoT console to confirm that the job is in progress.
To handle the failed statuses, see :ref:`aws_fota_troubleshooting`.

Applying the update
===================

For either integration, apply the update according to the image type:

* ``DFU_TARGET_IMAGE_TYPE_MCUBOOT`` - Reboot the device to run the new application.
* ``DFU_TARGET_IMAGE_TYPE_MODEM_DELTA`` - Reinitialize the modem to apply the modem firmware update.
* ``DFU_TARGET_IMAGE_TYPE_FULL_MODEM`` - Use :ref:`lib_fmfu_fdev` to write the image from external flash to the modem.
  Then reinitialize the modem.
  See :ref:`lib_dfu_target_full_modem_update` for details.
* ``DFU_TARGET_IMAGE_TYPE_CUSTOM`` - Apply the update using your application's custom DFU target.

.. _aws_fota_troubleshooting:

Troubleshooting
===============

The following sections list some common errors and possible solutions to them.

Known error codes
-----------------

ERROR: ``-NRF_ECONNREFUSED``:
   Connection refused - This indicates an error with the configured certificates.

ERROR: ``-NRF_EHOSTUNREACH``:
   Host is unreachable - This indicates that the download URL provided in the job document is wrong.

Content range is not defined:
   If you host the firmware image on a different server than in an S3 bucket, this error indicates that the Content-Range field is missing in the HTTP GET header.
   To fix this problem, configure the host server to provide this field.
   Also, confirm that your file is available from the browser without being logged into your AWS account.

Job message does not fit in the payload buffer:
   If a job message from AWS IoT Jobs is larger than :kconfig:option:`CONFIG_AWS_FOTA_PAYLOAD_SIZE`, the library drops the message and keeps the MQTT connection.
   The application receives the :c:enumerator:`AWS_FOTA_ERROR_CAUSE_PAYLOAD_TOO_LARGE` error cause.
   If the library can identify the job from the beginning of the message, it sets the job execution to ``FAILED`` with the ``PAYLOAD_TOO_LARGE`` reason in the status details.
   AWS IoT Jobs then does not send the job again.
   To fix this problem, increase the value of the :kconfig:option:`CONFIG_AWS_FOTA_PAYLOAD_SIZE` Kconfig option and create the job again.

Presigned URLs
--------------

When using the presigned URLs, you might need to increase the value of the following Kconfig options to accommodate the long file name and payload size of the presigned URL and the secure download of the image:

* :kconfig:option:`CONFIG_DOWNLOADER_MAX_FILENAME_SIZE`.
* :kconfig:option:`CONFIG_AWS_FOTA_PAYLOAD_SIZE` - Only if the job message is larger than the default value.
* :kconfig:option:`CONFIG_MBEDTLS_HEAP_SIZE` - If running Mbed TLS on the application core (Wi-Fi® builds).

Samples using the library
*************************

The :ref:`aws_iot` sample demonstrates how to update firmware through the AWS IoT library.

Limitations
***********

* AWS FOTA is not available on the ``qemu_x86`` board.
* If the :kconfig:option:`CONFIG_AWS_FOTA_DOWNLOAD_SECURITY_TAG` Kconfig option is not configured but HTTPS is selected as the protocol, the update job fails.
  For further information about HTTPS support, refer to :ref:`the HTTPS section of the Downloader library documentation <downloader_https>`.
* The library requires a Content-Range header to be present in the HTTP response from the server.
  This limitation is inherited from the :ref:`lib_downloader` library.

Dependencies
************

AWS FOTA requires the following components:

* :ref:`lib_fota_download` for downloading firmware images
* :ref:`lib_aws_jobs` for managing AWS IoT jobs
* cJSON (:kconfig:option:`CONFIG_CJSON_LIB`) for parsing job documents
* The HTTP URL parser (:kconfig:option:`CONFIG_HTTP_PARSER_URL`) for parsing firmware URLs

AWS FOTA automatically selects all these components except :ref:`lib_fota_download`.

API documentation
*****************

| Header file: :ncs-file:`/include/net/aws_fota.h`
| Source files: :file:`subsys/net/lib/aws_fota/`

.. doxygengroup:: aws_fota
