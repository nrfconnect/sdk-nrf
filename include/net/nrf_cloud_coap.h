/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef NRF_CLOUD_COAP_H_
#define NRF_CLOUD_COAP_H_

/** @file nrf_cloud_coap.h
 * @brief Module to provide nRF Cloud CoAP API
 */

#if defined(CONFIG_NRF_CLOUD_AGNSS)
#include <net/nrf_cloud_agnss.h>
#else
/* Forward declaration so struct nrf_cloud_coap_agnss_request compiles
 * in CoAP-only configurations that do not enable A-GNSS.
 */
struct nrf_modem_gnss_agnss_data_frame;
#endif
#if defined(CONFIG_NRF_CLOUD_PGPS)
#include <net/nrf_cloud_pgps.h>
#else
/* Forward declarations so nrf_cloud_coap_pgps_url_get compiles without CONFIG_NRF_CLOUD_PGPS */
struct nrf_cloud_coap_pgps_request;
struct nrf_cloud_pgps_result;
#endif
#include <net/nrf_cloud_codec.h>
/* <zephyr/net/coap.h> is always available and provides
 * enum coap_content_format. <zephyr/net/coap_client.h> requires
 * CONFIG_COAP_CLIENT_* symbols that only exist when CoAP client is
 * enabled, so it is only pulled in when this library is built with
 * CoAP support.
 */
#include <zephyr/net/coap.h>
#if defined(CONFIG_NRF_CLOUD_COAP)
#include <zephyr/net/coap_client.h>
#else
/* Work around missing Kconfigs upstream in coap_client.h */
#define coap_client_response_cb_t void *
struct coap_client {};
struct coap_client_option {};
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @brief nRF Cloud AGNSS CoAP request types */
enum nrf_cloud_coap_agnss_req_type {
	/** Request all assistance data */
	NRF_CLOUD_COAP_AGNSS_REQ_ASSISTANCE,
	/** Request only location (NRF_CLOUD_AGNSS_LOCATION) */
	NRF_CLOUD_COAP_AGNSS_REQ_LOCATION,
	/** Request the data specified by nrf_modem_gnss_agnss_data_frame */
	NRF_CLOUD_COAP_AGNSS_REQ_CUSTOM
};

/** @brief Data required for nRF Cloud Assisted GNSS (A-GNSS) request over CoAP */
struct nrf_cloud_coap_agnss_request {
	enum nrf_cloud_coap_agnss_req_type type;
	/** Required for custom request type (NRF_CLOUD_COAP_AGNSS_REQ_CUSTOM) */
	struct nrf_modem_gnss_agnss_data_frame *agnss_req;
	/** Optional; provide network info or set to NULL. The cloud cannot
	 * provide location assistance data if network info is NULL.
	 * The network info is always supplied by the caller; the library does not
	 * obtain it from the modem, so the modem_info library is not required.
	 */
	struct lte_lc_cells_info *net_info;
	/** Reduce set of ephemerides to only those visible at current
	 * location.  This reduces the overall size of the download, but
	 * may increase fix times towards the end of the validity period
	 * and/or if the device is actively traveling long distances.
	 */
	bool filtered;
	/** Constrain the set of ephemerides to only those currently
	 *  visible at or above the specified elevation threshold
	 *  angle in degrees. Range is 0 to 90.  Set to
	 *  NRF_CLOUD_AGNSS_MASK_ANGLE_NONE to exclude from request.
	 */
	uint8_t mask_angle;
};

/** @brief nRF Cloud Assisted GNSS (A-GNSS) result */
struct nrf_cloud_coap_agnss_result {
	/** User-provided buffer to hold AGNSS data */
	char *buf;
	/** Size of user-provided buffer */
	size_t buf_sz;
	/** Size of the AGNSS data copied into buffer */
	size_t agnss_sz;
};

/** @brief Data required for nRF Cloud location request */
struct nrf_cloud_coap_location_request {
	/** Cellular network information used in request */
	struct lte_lc_cells_info *cell_info;
	/** Wi-Fi network information used in request.
	 * The minimum number of access points required by nRF Cloud is
	 * defined by NRF_CLOUD_LOCATION_WIFI_AP_CNT_MIN. Access points with
	 * a local MAC address will not be included in the request.
	 */
	struct wifi_scan_info *wifi_info;
	/** Optionally specify do_reply, hi_conf, and fallback */
	const struct nrf_cloud_location_config *config;
};

/**
 * @defgroup nrf_cloud_coap nRF CoAP API
 *
 * @brief The functions in this library can return either positive or negative return values.
 *
 * @details Negative values are standard device-side errors defined in errno.h. These indicate
 * a failure to send the request to the cloud for various reasons, such as the device
 * is not connected to the cloud or the request contains invalid parameters.
 *
 * Positive values are cloud-side errors (CoAP result codes). These indicate the
 * cloud received the request but rejected it. This can occur either because of the
 * request itself or because of a cloud-side error. See the specific result code for
 * details. These are defined in zephyr/net/coap.h.
 * @{
 */

/* Transport functions */
/** @brief Initialize nRF Cloud CoAP library.
 *
 * @return 0 if initialization was successful, otherwise, a negative error number.
 */
int nrf_cloud_coap_init(void);

/**
 * @brief Select the LTE PDP context for future nRF Cloud CoAP connections.
 *
 * Set before connecting. The context ID is stored and mapped to the PDN ID used by DNS and
 * socket binding each time a connection is made, so that re-attaches of the modem are handled.
 * Context ID 0 selects the default context.
 * The function fails if the internal CoAP client already has an open socket.
 *
 * @param pdn_context_id LTE PDP context ID, such as the ID returned by
 *                       @ref lte_lc_pdn_ctx_create.
 *
 * @return 0 on success.
 * @retval -EBUSY The CoAP socket is open.
 *
 * The context ID is mapped to a PDN ID with the ``AT%XGETPDNID`` AT command, so no LTE link
 * control library is needed. A failure to map the context ID is reported by
 * @ref nrf_cloud_coap_connect.
 */
int nrf_cloud_coap_pdn_context_id_set(uint8_t pdn_context_id);

/**
 * @brief Get the LTE PDP context ID set with @ref nrf_cloud_coap_pdn_context_id_set.
 *
 * @return The PDP context ID; 0 for the default context.
 */
uint8_t nrf_cloud_coap_pdn_context_id_get(void);


/**
 * @brief Connect to and obtain authorization to access the nRF Cloud CoAP server.
 * The full DTLS handshake is performed, and on success, a connection ID (CID) is
 * obtained. The CID allows the connection to be paused with @ref nrf_cloud_coap_pause and resumed
 * with @ref nrf_cloud_coap_resume without redoing the full handshake.
 * Use @ref nrf_cloud_coap_keepopen_is_supported to check if network conditions allow the pause and
 * resume actions.
 *
 * This function must return 0 indicating success so that the other functions below,
 * other than nrf_cloud_coap_disconnect(), will not immediately return an error when called.
 *
 * @param app_ver Version to report to the shadow; can be NULL.
 *
 * @return 0 if authorized successfully, otherwise, an error number.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 * @retval -EACCES if @ref nrf_cloud_coap_init has not been called.
 */
int nrf_cloud_coap_connect(const char * const app_ver);

/**
 * @brief Pause CoAP connection.
 *
 * This function temporarily pauses the nRF Cloud CoAP connection so that
 * another DTLS socket can be opened and used. Once the new socket is no longer needed,
 * close it and use nrf_cloud_coap_resume() to resume using CoAP.
 * Do not call nrf_cloud_coap_disconnect() nor shut down the LTE connection,
 * or the requisite data for the socket will be discarded in the modem,
 * and the connection cannot be resumed. In that case, call nrf_cloud_coap_connect(),
 * which results in a full DTLS handshake.
 *
 * @retval -EACCES if DTLS CID was not active or the connection was not authenticated.
 * @retval -EAGAIN if an error occurred while saving the connection; it is still usable.
 * @retval -EINVAL if the operation could not be performed.
 * @retval -ENOMEM if too many connections are already saved (four).
 * @retval 0 If successful.
 */
int nrf_cloud_coap_pause(void);

/**
 * @brief Resume CoAP connection.
 *
 * This function restores a previous connection for use.
 *
 * @retval -EACCES if the connection was not previously paused.
 * @retval -EAGAIN if an error occurred while loading the connection.
 * @retval -EINVAL if the operation could not be performed.
 * @retval 0 If successful.
 */
int nrf_cloud_coap_resume(void);

/**
 * @brief Update the device's shadow with current info for all configured sections.
 *
 * This function sends updated info to nRF Cloud for all sections of the shadow that are configured
 * in Kconfig.
 *
 * Possible sections is set by:
 * - CONFIG_NRF_CLOUD_SEND_DEVICE_STATUS
 * - CONFIG_NRF_CLOUD_SEND_DEVICE_STATUS_NETWORK
 * - CONFIG_NRF_CLOUD_SEND_DEVICE_STATUS_SIM
 * - CONFIG_NRF_CLOUD_SEND_DEVICE_STATUS_CONN_INF
 * - CONFIG_NRF_CLOUD_SEND_SERVICE_INFO_FOTA
 *
 * @param app_ver Version to report to the shadow; can be NULL.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @retval -ENODEV No info sections are enabled in Kconfig.
 * @return 0 If successful, non-zero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_shadow_configured_info_update(const char * const app_ver);

/**
 * @brief Update the device's shadow with current network information.
 *
 * This function sends updated network information to nRF Cloud. It can be
 * called at any time to refresh the shadow with current network conditions
 * (for example, after a cell tower handoff, network mode change, or reconnection
 * after network loss).
 *
 * The network information includes: current band, area code, cell ID,
 * IP address, network mode (LTE-M/NB-IoT), and operator.
 *
 * Requires CONFIG_NRF_CLOUD_SEND_DEVICE_STATUS_NETWORK to be enabled.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @retval -ENODEV Network info sending is not enabled in Kconfig.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_shadow_network_info_update(void);

/**@brief Check if you can pause and resume safely.
 *
 * Check if the device can avoid performing a full handshake after a temporary network outage ends.
 *
 * @retval false if SO_KEEPOPEN is not supported.
 * @retval true if it is supported.
 */
bool nrf_cloud_coap_keepopen_is_supported(void);

/**
 * @brief Disconnect the nRF Cloud CoAP connection.
 *
 * This does not teardown the thread in coap_client, as there is no way to do so.
 * The thread's call to poll(sock) will fail, resulting in an error message.
 * This is expected. Call nrf_cloud_coap_connect() to re-establish the connection, and
 * the thread in coap_client will resume.
 *
 * @return 0 if the socket was closed successfully, or a negative error number.
 */
int nrf_cloud_coap_disconnect(void);

/* nRF Cloud service functions */

/**
 * @brief Request nRF Cloud CoAP Assisted GNSS (A-GNSS) data.
 *
 * @param[in]     request Data to be provided in API call.
 * @param[in,out] result Structure pointing to caller-provided buffer in which to store A-GNSS data.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @retval -EINVAL will be returned, and an error message printed, if invalid parameters
 *          are given.
 * @retval -ENOBUFS will be returned, and an error message printed, if there is not enough
 *          buffer space to store retrieved A-GNSS data.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_agnss_data_get(struct nrf_cloud_coap_agnss_request const *const request,
				  struct nrf_cloud_coap_agnss_result *result);

/**
 * @brief Request URL for nRF Cloud Predicted GPS (P-GPS) data.
 *
 *  After a successful call to this function, pass the file_location to
 *  nrf_cloud_pgps_update(), which then downloads and processes the file's binary P-GPS data.
 *
 * @param[in]     request       Data to be provided in API call.
 * @param[in,out] file_location Structure that will contain the host and path to
 *                              the prediction file.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_pgps_url_get(struct nrf_cloud_coap_pgps_request const *const request,
				 struct nrf_cloud_pgps_result *file_location);

/**
 * @brief Send a sensor value to nRF Cloud.
 *
 *  The sensor message is sent either as a non-confirmable or confirmable CoAP message.
 *  Use non-confirmable when sending low priority information for which some data loss is
 *  acceptable.
 *
 * @param[in]     app_id The app ID identifying the type of data. See the values
 *                       that begin with NRF_CLOUD_JSON_APPID_ in nrf_cloud_defs.h. You may
 *                       also use custom names.
 * @param[in]     value  Sensor reading.
 * @param[in]     ts_ms  Timestamp the data was measured, or NRF_CLOUD_NO_TIMESTAMP.
 * @param[in]     confirmable Select whether to use a CON or NON CoAP transfer.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_sensor_send(const char *app_id, double value, int64_t ts_ms, bool confirmable);

/**
 * @brief Send a message to nRF Cloud.
 *
 *  The JSON or CBOR message is sent either as a non-confirmable or confirmable CoAP message.
 *  Use non-confirmable when sending low priority information for which some data loss is
 *  acceptable.
 *
 * @param[in]     app_id     The app_id identifying the type of data. See the values in
 *                           nrf_cloud_defs.h that begin with  NRF_CLOUD_JSON_APPID_.
 *                           You may also use custom names.
 * @param[in]     message    The string to send.
 * @param[in]     json       Set true if the data should be sent in JSON format, otherwise CBOR.
 * @param[in]     ts_ms      Timestamp the data was measured, or NRF_CLOUD_NO_TIMESTAMP.
 * @param[in]     confirmable Select whether to use a CON or NON CoAP transfer.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_message_send(const char *app_id, const char *message, bool json, int64_t ts_ms,
				bool confirmable);

/**
 * @brief Send a preencoded JSON message to nRF Cloud.
 *
 *  The JSON message is sent either as a non-confirmable or confirmable CoAP message.
 *  Use non-confirmable when sending low priority information for which some data loss is
 *  acceptable.
 *
 * @param[in]     message    The string to send.
 * @param[in]     bulk       Set true if message is an array of JSON messages
 *                           to be sent to the bulk topic.
 * @param[in]     confirmable Select whether to use a CON or NON CoAP transfer.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_json_message_send(const char *message, bool bulk, bool confirmable);

/**
 * @brief Send the device location in the @ref nrf_cloud_gnss_data PVT field to nRF Cloud.
 *
 *  The location message is sent as either a non-confirmable or confirmable CoAP message. Only
 *  @ref NRF_CLOUD_GNSS_TYPE_PVT is supported.
 *
 * @param[in]     gnss A pointer to an @ref nrf_cloud_gnss_data struct indicating the device
 *                     location, usually as determined by the GNSS unit.
 * @param[in]     confirmable Select whether to use a CON or NON CoAP transfer.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_location_send(const struct nrf_cloud_gnss_data * const gnss, bool confirmable);

/**
 * @brief Request device location from nRF Cloud.
 *
 * At least one of cell_info or wifi_info must be provided within the request.
 *
 * @param[in]     request Data to be provided in API call.
 * @param[in,out] result Location information.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_location_get(struct nrf_cloud_coap_location_request const *const request,
				struct nrf_cloud_location_result *const result);

/**
 * @brief Request current nRF Cloud FOTA job info for the device.
 *
 * @param[out]    job Parsed job info. If no job exists, type will
 *                    be set to invalid. If a job exists, user must call
 *                    @ref nrf_cloud_coap_fota_job_free to free the memory
 *                    allocated by this function.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_fota_job_get(struct nrf_cloud_fota_job_info *const job);

/**
 * @brief Free memory allocated by nrf_cloud_coap_current_fota_job_get().
 *
 * @param[in,out] job Job info to be freed.
 *
 */
void nrf_cloud_coap_fota_job_free(struct nrf_cloud_fota_job_info *const job);

/**
 * @brief Update the status of the specified nRF Cloud FOTA job.
 *
 * @param[in]     job_id Null-terminated FOTA job identifier.
 * @param[in]     status Status of the FOTA job.
 * @param[in]     details Null-terminated string containing details of the
 *                job, such as an error description.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_fota_job_update(const char *const job_id,
	const enum nrf_cloud_fota_status status, const char * const details);

/**
 * @brief Query the device's delta or desired shadow section. The delta section indicates
 * differences between the desired and reported sections. Clear the delta by aligning the
 * desired and reported sections using @ref nrf_cloud_coap_shadow_desired_update or
 * @ref nrf_cloud_coap_shadow_state_update, respectively.
 *
 * @param[in,out] buf     Pointer to memory in which to receive the delta.
 * @param[in,out] buf_len Size of buffer, will be set to the incoming length.
 * @param[in]     delta   True to request only changes in the shadow, if any; otherwise,
 *                        all of the desired section.
 *                        If there is no data in the specified section, the return value will be 0
 *                        and the value of buf_len will be 0.
 * @param[in]     format  Content format of the returned data. Supported values are
 *			  COAP_CONTENT_FORMAT_APP_OCTET_STREAM, COAP_CONTENT_FORMAT_APP_JSON,
 *			  and COAP_CONTENT_FORMAT_APP_CBOR.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @retval -E2BIG Shadow data was received, but truncated because the provided buffer was
 *		  not big enough.
 * @return      0 If successful, nonzero if failed.
 *		  Negative values are device-side errors defined in errno.h.
 *		  Positive values are cloud-side errors (CoAP result codes)
 *		  defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_shadow_get(char *buf, size_t *buf_len, bool delta,
			      enum coap_content_format format);

/**
 * @brief Update the device's "reported state" in the shadow through the state/update CoAP resource.
 * This is used both to report the current state of the device as well as to accept settings
 * changes received in a shadow delta.
 *
 * @param[in]     shadow_json Null-terminated JSON string to be written to the device's shadow.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_shadow_state_update(const char * const shadow_json);

/**
 * @brief Update the device's "desired state" in the shadow through the state/desired CoAP resource.
 * Normally, this is only used to silence a shadow delta that is incompatible with the device,
 * by overwriting the invalid desired values with the reported values.
 *
 * @param[in]     shadow_json Null-terminated JSON string to be written to the device's shadow.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_shadow_desired_update(const char * const shadow_json);

/**
 * @brief Update the device's reported shadow section with information about the device, network,
 * modem, SIM card, and FOTA capabilities.
 *
 * @param[in]     dev_status Device status to be encoded.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_shadow_device_status_update(const struct nrf_cloud_device_status
					       *const dev_status);

/**
 * @brief Update the device's "serviceInfo" section in the shadow. This section informs nRF Cloud
 * of the device's FOTA capabilities.
 *
 * @param[in]     svc_inf Service info items to be updated in the shadow.
 *
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_shadow_service_info_update(const struct nrf_cloud_svc_info * const svc_inf);

/**
 * @brief Process any elements of the shadow relevant to this library.
 *
 * One such element is the control section, which specifies the log level.
 *
 * If application-specific delta data exists, it will be provided in delta_out.
 *
 * @param[in] in_data A pointer to a structure with the length and a pointer to the delta received.
 * @param[out] delta_out A pointer to a structure that contains application-specific delta data.
 *
 * @retval -ENOMSG Error decoding input data.
 * @retval 0 Success, no application-specific delta data.
 * @retval 1 Success, application-specific delta data exists.
 *           Caller is responsible for the memory in delta_out; free with @ref nrf_cloud_obj_free.
 */
int nrf_cloud_coap_shadow_delta_process(const struct nrf_cloud_data *in_data,
					struct nrf_cloud_obj *const delta_out);

/**
 * @brief Send raw bytes to nRF Cloud on the /msg/d2c/raw topic. The data sent can be for any
 * purpose.
 *
 * @param[in]     buf buffer with binary string.
 * @param[in]     buf_len  length of buf in bytes.
 * @param[in]     confirmable Select whether to use a CON or NON CoAP transfer.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_bytes_send(uint8_t *buf, size_t buf_len, bool confirmable);

/**
 * @brief Send an nRF Cloud object
 *
 * This only supports sending of the CoAP CBOR or JSON type objects or a pre-encoded CBOR buffer.
 * If the object is actually an array of JSON objects, it will be sent to the d2c/bulk topic,
 * otherwise all other documents are sent to the d2c topic. See the @ref nrf_cloud_obj_bulk_init()
 * function.
 *
 * @param[in]     obj An nRF Cloud object. Will be encoded first if obj->enc_src is
 * NRF_CLOUD_ENC_SRC_NONE.
 * @param[in]     confirmable Select whether to use a CON or NON CoAP transfer.
 *
 * @retval -EACCES Device does not have a valid nRF Cloud CoAP connection.
 * @return 0 If successful, nonzero if failed.
 *           Negative values are device-side errors defined in errno.h.
 *           Positive values are cloud-side errors (CoAP result codes)
 *           defined in zephyr/net/coap.h.
 */
int nrf_cloud_coap_obj_send(struct nrf_cloud_obj *const obj, bool confirmable);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* NRF_CLOUD_COAP_H_ */
