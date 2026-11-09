/*
 * Copyright (c) 2020 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/buf.h>
#include <zephyr/sys/byteorder.h>
#include <sdc_hci.h>
#include <sdc_hci_cmd_controller_baseband.h>
#include <sdc_hci_cmd_info_params.h>
#include <sdc_hci_cmd_le.h>
#include <sdc_hci_cmd_link_control.h>
#include <sdc_hci_cmd_status_params.h>
#include <sdc_hci_vs.h>

#include "hci_internal.h"
#include "hci_internal_wrappers.h"

#define CMD_COMPLETE_MIN_SIZE (BT_HCI_EVT_HDR_SIZE \
				+ sizeof(struct bt_hci_evt_cmd_complete) \
				+ sizeof(struct bt_hci_evt_cc_status))

enum type_of_adv_cmd {
	ADV_COMMAND_TYPE_NONE,
	ADV_COMMAND_TYPE_LEGACY,
	ADV_COMMAND_TYPE_EXTENDED,
};

static struct
{
	bool occurred; /**< Set in only one execution context */
	uint8_t raw_event[BT_BUF_EVT_RX_SIZE];
} cmd_complete_or_status;

#if defined(CONFIG_BT_HCI_ACL_FLOW_CONTROL)
static uint8_t num_completed_packet_command_status;
#endif /* CONFIG_BT_HCI_ACL_FLOW_CONTROL */

static hci_internal_user_cmd_handler_t user_cmd_handler;

static bool command_generates_command_complete_event(uint16_t hci_opcode)
{
	switch (hci_opcode) {
	case SDC_HCI_OPCODE_CMD_LC_DISCONNECT:
	case SDC_HCI_OPCODE_CMD_LE_SET_PHY:
	case SDC_HCI_OPCODE_CMD_LC_READ_REMOTE_VERSION_INFORMATION:
	case SDC_HCI_OPCODE_CMD_LE_CREATE_CONN:
	case SDC_HCI_OPCODE_CMD_LE_CONN_UPDATE:
	case SDC_HCI_OPCODE_CMD_LE_READ_REMOTE_FEATURES:
	case SDC_HCI_OPCODE_CMD_LE_ENABLE_ENCRYPTION:
	case SDC_HCI_OPCODE_CMD_LE_EXT_CREATE_CONN:
	case SDC_HCI_OPCODE_CMD_LE_EXT_CREATE_CONN_V2:
	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_CREATE_SYNC:
	case SDC_HCI_OPCODE_CMD_LE_REQUEST_PEER_SCA:
	case SDC_HCI_OPCODE_CMD_LE_READ_REMOTE_TRANSMIT_POWER_LEVEL:
	case SDC_HCI_OPCODE_CMD_VS_CONN_UPDATE:
	case SDC_HCI_OPCODE_CMD_VS_WRITE_REMOTE_TX_POWER:
	case SDC_HCI_OPCODE_CMD_LE_ACCEPT_CIS_REQUEST:
	case SDC_HCI_OPCODE_CMD_LE_CREATE_CIS:
	case SDC_HCI_OPCODE_CMD_LE_BIG_CREATE_SYNC:
	case SDC_HCI_OPCODE_CMD_LE_CREATE_BIG:
	case SDC_HCI_OPCODE_CMD_LE_CREATE_BIG_TEST:
	case SDC_HCI_OPCODE_CMD_LE_TERMINATE_BIG:
	case SDC_HCI_OPCODE_CMD_LE_SUBRATE_REQUEST:
#if defined(CONFIG_BT_CTLR_CHANNEL_SOUNDING)
	case SDC_HCI_OPCODE_CMD_LE_CS_READ_REMOTE_SUPPORTED_CAPABILITIES:
#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_CS_SECURITY_ENABLE:
#endif /* CONFIG_BT_CENTRAL */
	case SDC_HCI_OPCODE_CMD_LE_CS_READ_REMOTE_FAE_TABLE:
	case SDC_HCI_OPCODE_CMD_LE_CS_CREATE_CONFIG:
	case SDC_HCI_OPCODE_CMD_LE_CS_REMOVE_CONFIG:
	case SDC_HCI_OPCODE_CMD_LE_CS_PROCEDURE_ENABLE:
#if defined(CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST)
	case SDC_HCI_OPCODE_CMD_LE_CS_TEST_END:
#endif /* CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST */
#endif /* CONFIG_BT_CTLR_CHANNEL_SOUNDING */
#if defined(CONFIG_BT_CTLR_EXTENDED_FEAT_SET)
	case SDC_HCI_OPCODE_CMD_LE_READ_ALL_REMOTE_FEATURES:
#endif /* CONFIG_BT_CTLR_EXTENDED_FEAT_SET */
#if defined(CONFIG_BT_CTLR_FRAME_SPACE_UPDATE)
	case SDC_HCI_OPCODE_CMD_LE_FRAME_SPACE_UPDATE:
#endif /* CONFIG_BT_CTLR_FRAME_SPACE_UPDATE */
#if defined(CONFIG_BT_CTLR_SHORTER_CONNECTION_INTERVALS)
	case SDC_HCI_OPCODE_CMD_LE_CONN_RATE_REQUEST:
#endif /* CONFIG_BT_CTLR_SHORTER_CONNECTION_INTERVALS */
#if defined(CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION)
	case SDC_HCI_OPCODE_CMD_VS_CHANNEL_REPORTING_ENABLE:
#endif /* CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION */
		return false;
	default:
		return true;
	}
}

static void encode_command_status(uint8_t * const event,
				  uint16_t hci_opcode,
				  uint8_t status_code)
{

	struct bt_hci_evt_hdr *evt_hdr = (struct bt_hci_evt_hdr *)event;
	struct bt_hci_evt_cmd_status *evt_data =
			(struct bt_hci_evt_cmd_status *)&event[BT_HCI_EVT_HDR_SIZE];

	evt_hdr->evt = BT_HCI_EVT_CMD_STATUS;
	evt_hdr->len = sizeof(struct bt_hci_evt_cmd_status);

	evt_data->status = status_code;
	evt_data->ncmd = 1;
	evt_data->opcode = hci_opcode;
}

static void encode_command_complete_header(uint8_t * const event,
					   uint16_t hci_opcode,
					   uint8_t param_length,
					   uint8_t status)
{
	struct bt_hci_evt_hdr *evt_hdr = (struct bt_hci_evt_hdr *)event;
	struct bt_hci_evt_cmd_complete *evt_data =
			(struct bt_hci_evt_cmd_complete *)&event[BT_HCI_EVT_HDR_SIZE];

	evt_hdr->evt = BT_HCI_EVT_CMD_COMPLETE;
	evt_hdr->len = param_length;
	evt_data->ncmd = 1;
	evt_data->opcode = hci_opcode;
	event[BT_HCI_EVT_HDR_SIZE + sizeof(struct bt_hci_evt_cmd_complete)] = status;
}

/* Return true if the host has been using both legacy and extended HCI commands
 * since last HCI reset.
 */
static bool check_and_handle_is_host_using_legacy_and_extended_commands(uint8_t *cmd_in,
									uint16_t opcode)
{
#if defined(CONFIG_BT_HCI_HOST)
	/* For a combined host and controller build, we know that the zephyr
	 * host is used. For this case we know that the host is not
	 * combining legacy and extended commands. Therefore we can
	 * simplify this validation.
	 */
	return false;
#else
	/* A host is not allowed to use both legacy and extended HCI commands.
	 * See Bluetooth Core Specification, Vol 2, Part E, Section 3.1.1 -
	 * Legacy and extended advertising.
	 */
	static enum type_of_adv_cmd type_of_adv_cmd_used_since_reset = ADV_COMMAND_TYPE_NONE;
	enum type_of_adv_cmd type_of_adv_cmd_needed = ADV_COMMAND_TYPE_NONE;

	uint8_t command_complete_param_length =
		sizeof(struct bt_hci_evt_cmd_complete) + sizeof(struct bt_hci_evt_cc_status);
	uint8_t *const raw_event_out = &cmd_complete_or_status.raw_event[0];
	uint8_t *const event_out_params = &raw_event_out[CMD_COMPLETE_MIN_SIZE];
	uint8_t const *cmd_params = &cmd_in[BT_HCI_CMD_HDR_SIZE];
	(void)cmd_params;

	switch (opcode) {
#if defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_PARAMS:
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_PARAMS_V2:
	case SDC_HCI_OPCODE_CMD_LE_READ_NUMBER_OF_SUPPORTED_ADV_SETS:
#endif /* CONFIG_BT_BROADCASTER */
#if defined(CONFIG_BT_PER_ADV_SYNC)
	case SDC_HCI_OPCODE_CMD_LE_READ_PERIODIC_ADV_LIST_SIZE:
#endif /* CONFIG_BT_PER_ADV_SYNC */
#if defined(CONFIG_BT_PER_ADV_SYNC) || defined(CONFIG_BT_BROADCASTER)
		/* Extended command which generates a command complete with exactly one byte
		 * payload.
		 */
		command_complete_param_length += 1;
		event_out_params[0] = 0;
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
#endif /* CONFIG_BT_PER_ADV_SYNC || CONFIG_BT_BROADCASTER */

#if defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_DATA:
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_SCAN_RESPONSE_DATA:
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_ENABLE:
	case SDC_HCI_OPCODE_CMD_LE_REMOVE_ADV_SET:
	case SDC_HCI_OPCODE_CMD_LE_CLEAR_ADV_SETS:
#if defined(CONFIG_BT_PER_ADV)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_PARAMS:
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_DATA:
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_ENABLE:
#endif /* CONFIG_BT_PER_ADV */
#endif /* CONFIG_BT_BROADCASTER */
#if defined(CONFIG_BT_OBSERVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_SCAN_PARAMS:
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_SCAN_ENABLE:
#endif /* CONFIG_BT_OBSERVER */
#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_EXT_CREATE_CONN:
#if defined(CONFIG_BT_CTLR_SDC_PAWR_ADV)
	case SDC_HCI_OPCODE_CMD_LE_EXT_CREATE_CONN_V2:
#endif /* CONFIG_BT_CTLR_SDC_PAWR_ADV */
#endif /* CONFIG_BT_CENTRAL */
#if defined(CONFIG_BT_PER_ADV_SYNC)
	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_CREATE_SYNC:
	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_CREATE_SYNC_CANCEL:
	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_TERMINATE_SYNC:
	case SDC_HCI_OPCODE_CMD_LE_ADD_DEVICE_TO_PERIODIC_ADV_LIST:
	case SDC_HCI_OPCODE_CMD_LE_REMOVE_DEVICE_FROM_PERIODIC_ADV_LIST:
	case SDC_HCI_OPCODE_CMD_LE_CLEAR_PERIODIC_ADV_LIST:
#endif /* CONFIG_BT_PER_ADV_SYNC */
#if defined(CONFIG_BT_PER_ADV_SYNC_TRANSFER_RECEIVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_DEFAULT_PERIODIC_ADV_SYNC_TRANSFER_PARAMS:
#endif /* CONFIG_BT_PER_ADV_SYNC_TRANSFER_RECEIVER */
#if defined(CONFIG_BT_BROADCASTER) || defined(CONFIG_BT_OBSERVER) || defined(CONFIG_BT_CENTRAL) || \
	defined(CONFIG_BT_PER_ADV_SYNC) || defined(CONFIG_BT_PER_ADV_SYNC_TRANSFER_RECEIVER)
		/* Extended command which generates a command complete with no extra parameters
		 * or that generates a command status.
		 */
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
#endif

#if defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_LE_READ_MAX_ADV_DATA_LENGTH:
		/* Extended command which generates a command complete with exactly two bytes of
		 * payload.
		 */
		command_complete_param_length += 2;
		event_out_params[0] = 0;
		event_out_params[1] = 0;
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
#endif /* CONFIG_BT_BROADCASTER */

#if defined(CONFIG_BT_BROADCASTER)
#if defined(CONFIG_BT_CTLR_SDC_PAWR_ADV)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_PARAMS_V2:
		/* The command complete contains the handle (first argument in the command) */
		command_complete_param_length +=
			sizeof(sdc_hci_cmd_le_set_periodic_adv_params_v2_return_t);
		memcpy(event_out_params, cmd_params,
			   sizeof(sdc_hci_cmd_le_set_periodic_adv_params_v2_return_t));
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_SUBEVENT_DATA:
		/* The command complete contains the handle (first argument in the command) */
		command_complete_param_length +=
			sizeof(sdc_hci_cmd_le_set_periodic_adv_subevent_data_return_t);
		memcpy(event_out_params, cmd_params,
			   sizeof(sdc_hci_cmd_le_set_periodic_adv_subevent_data_return_t));
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
#endif /* CONFIG_BT_CTLR_SDC_PAWR_ADV */
#endif /* CONFIG_BT_BROADCASTER */

#if defined(CONFIG_BT_CTLR_SDC_PAWR_SYNC)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_SYNC_SUBEVENT:
		/* The command complete contains the handle (first argument in the command) */
		command_complete_param_length +=
			sizeof(sdc_hci_cmd_le_set_periodic_sync_subevent_return_t);
		memcpy(event_out_params, cmd_params,
			   sizeof(sdc_hci_cmd_le_set_periodic_sync_subevent_return_t));
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_RESPONSE_DATA:
		/* The command complete contains the handle (first argument in the command) */
		command_complete_param_length +=
			sizeof(sdc_hci_cmd_le_set_periodic_adv_response_data_return_t);
		memcpy(event_out_params, cmd_params,
			   sizeof(sdc_hci_cmd_le_set_periodic_adv_response_data_return_t));
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
#endif /* CONFIG_BT_CTLR_SDC_PAWR_SYNC */

#if defined(CONFIG_BT_PER_ADV_SYNC_TRANSFER_RECEIVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_SYNC_TRANSFER_PARAMS:
		/* The command complete contains the handle (first argument in the command) */
		command_complete_param_length +=
			sizeof(sdc_hci_cmd_le_periodic_adv_sync_transfer_return_t);
		memcpy(event_out_params, cmd_params,
			   sizeof(sdc_hci_cmd_le_periodic_adv_sync_transfer_return_t));
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_EXTENDED;
		break;
#endif /* CONFIG_BT_PER_ADV_SYNC_TRANSFER_RECEIVER */

#if defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_LE_SET_ADV_PARAMS:
	case SDC_HCI_OPCODE_CMD_LE_SET_ADV_DATA:
	case SDC_HCI_OPCODE_CMD_LE_SET_SCAN_RESPONSE_DATA:
	case SDC_HCI_OPCODE_CMD_LE_SET_ADV_ENABLE:
#endif /* CONFIG_BT_BROADCASTER */
#if defined(CONFIG_BT_OBSERVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_SCAN_PARAMS:
	case SDC_HCI_OPCODE_CMD_LE_SET_SCAN_ENABLE:
#endif /* CONFIG_BT_OBSERVER */
#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_CREATE_CONN:
#endif /* CONFIG_BT_CENTRAL */
#if defined(CONFIG_BT_BROADCASTER) || defined(CONFIG_BT_OBSERVER) || defined(CONFIG_BT_CENTRAL)
		/* Legacy command which generates a command complete with no extra parameters
		 * or that generates a command status.
		 */
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_LEGACY;
		break;
#endif /* CONFIG_BT_BROADCASTER || CONFIG_BT_OBSERVER || CONFIG_BT_CENTRAL */

#if defined(CONFIG_BT_OBSERVER) && !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_READ_ADV_PHYSICAL_CHANNEL_TX_POWER:
		/* Legacy command which generates a command complete with exactly one byte payload.
		 */
		command_complete_param_length += 1;
		event_out_params[0] = 0;
		type_of_adv_cmd_needed = ADV_COMMAND_TYPE_LEGACY;
		break;
#endif /* defined(CONFIG_BT_OBSERVER) && !defined(CONFIG_BT_HCI_HOST) */

	case SDC_HCI_OPCODE_CMD_CB_RESET:
		type_of_adv_cmd_used_since_reset = ADV_COMMAND_TYPE_NONE;
		return false;
	default:
		/* Ignore command */
		return false;
	}

	/* If this is the first extended/legacy command, store the type. */
	if (type_of_adv_cmd_used_since_reset == ADV_COMMAND_TYPE_NONE) {
		type_of_adv_cmd_used_since_reset = type_of_adv_cmd_needed;
		return false;
	}

	/* If extended/legacy is mixed, generate a command complete / command status. */
	if (type_of_adv_cmd_used_since_reset != type_of_adv_cmd_needed) {
		/* The host is violating the specification
		 * by mixing legacy and extended commands.
		 */
		if (command_generates_command_complete_event(opcode)) {
			(void)encode_command_complete_header(raw_event_out, opcode,
								 command_complete_param_length,
								 BT_HCI_ERR_CMD_DISALLOWED);
		} else {
			(void)encode_command_status(cmd_complete_or_status.raw_event, opcode,
							BT_HCI_ERR_CMD_DISALLOWED);
		}
		return true;
	}

	return false;
#endif /* CONFIG_BT_HCI */
}

void hci_internal_supported_commands(sdc_hci_ip_supported_commands_t *cmds)
{
	memset(cmds, 0, sizeof(*cmds));

#if defined(CONFIG_BT_CONN)
	cmds->hci_disconnect = 1;
	cmds->hci_read_remote_version_information = 1;
#endif

	cmds->hci_set_event_mask = 1;
	cmds->hci_reset = 1;

#if defined(CONFIG_BT_CONN)
	cmds->hci_read_transmit_power_level = 1;
#endif

#if defined(CONFIG_BT_HCI_ACL_FLOW_CONTROL)
	cmds->hci_set_controller_to_host_flow_control = 1;
	cmds->hci_host_buffer_size = 1;
	cmds->hci_host_number_of_completed_packets = 1;
#endif

	cmds->hci_read_local_version_information = 1;
	cmds->hci_read_local_supported_features = 1;
	cmds->hci_read_bd_addr = 1;

#if defined(CONFIG_BT_CTLR_CONN_RSSI)
	cmds->hci_read_rssi = 1;
#endif

#if defined(CONFIG_BT_CTLR_LE_ENC) && defined(CONFIG_BT_CTLR_LE_PING)
	cmds->hci_set_event_mask_page_2 = 1;
#endif

	cmds->hci_le_set_event_mask = 1;
	cmds->hci_le_read_buffer_size_v1 = 1;
	cmds->hci_le_read_local_supported_features = 1;
	cmds->hci_le_set_random_address = 1;

#if defined(CONFIG_BT_BROADCASTER)
	cmds->hci_le_set_advertising_parameters = 1;
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_read_advertising_physical_channel_tx_power = 1;
#endif
	cmds->hci_le_set_advertising_data = 1;
	cmds->hci_le_set_scan_response_data = 1;
	cmds->hci_le_set_advertising_enable = 1;
#if defined(CONFIG_BT_CTLR_SDC_DATA_RELATED_ADDRESS_CHANGES)
	cmds->hci_le_set_data_related_address_changes = 1;
#endif
#endif

#if defined(CONFIG_BT_OBSERVER)
	cmds->hci_le_set_scan_parameters = 1;
	cmds->hci_le_set_scan_enable = 1;
#endif

#if defined(CONFIG_BT_CENTRAL)
	cmds->hci_le_create_connection = 1;
	cmds->hci_le_create_connection_cancel = 1;
#endif

#if defined(CONFIG_BT_CTLR_FILTER_ACCEPT_LIST)
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_read_filter_accept_list_size = 1;
#endif
	cmds->hci_le_clear_filter_accept_list = 1;
	cmds->hci_le_add_device_to_filter_accept_list = 1;
	cmds->hci_le_remove_device_from_filter_accept_list = 1;
#endif

#if defined(CONFIG_BT_CENTRAL)
	cmds->hci_le_connection_update = 1;
#endif

#if defined(CONFIG_BT_CENTRAL) || defined(CONFIG_BT_CTLR_ADV_EXT) ||                               \
	defined(CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION)
	cmds->hci_le_set_host_channel_classification = 1;
#endif

#if defined(CONFIG_BT_CONN)
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_read_channel_map = 1;
#endif
	cmds->hci_le_read_remote_features = 1;
#endif

#if defined(CONFIG_BT_CTLR_CRYPTO)
	cmds->hci_le_encrypt = 1;
#endif

#if !defined(CONFIG_BT_HOST_CRYPTO_PRNG)
	cmds->hci_le_rand = 1;
#endif

#if defined(CONFIG_BT_CTLR_LE_ENC) && defined(CONFIG_BT_CENTRAL)
	cmds->hci_le_enable_encryption = 1;
#endif

#if defined(CONFIG_BT_CTLR_LE_ENC) && defined(CONFIG_BT_PERIPHERAL)
	cmds->hci_le_long_term_key_request_reply = 1;
	cmds->hci_le_long_term_key_request_negative_reply = 1;
#endif

	cmds->hci_le_read_supported_states = 1;

#if defined(CONFIG_BT_CTLR_DTM_HCI)
	cmds->hci_le_receiver_test_v1 = 1;
	cmds->hci_le_transmitter_test_v1 = 1;
	cmds->hci_le_test_end = 1;
	cmds->hci_le_receiver_test_v2 = 1;
	cmds->hci_le_transmitter_test_v2 = 1;
#endif

#if defined(CONFIG_BT_CTLR_DTM_HCI_RX_V3)
	cmds->hci_le_receiver_test_v3 = 1;
#endif

#if defined(CONFIG_BT_CTLR_DTM_HCI_TX_V3)
	cmds->hci_le_transmitter_test_v3 = 1;
#endif

#if defined(CONFIG_BT_CTLR_DTM_HCI_TX_V4)
	cmds->hci_le_transmitter_test_v4 = 1;
#endif

#if defined(CONFIG_BT_CTLR_LE_ENC) && defined(CONFIG_BT_CTLR_LE_PING)
	cmds->hci_read_authenticated_payload_timeout = 1;
	cmds->hci_write_authenticated_payload_timeout = 1;
#endif

#if defined(CONFIG_BT_CTLR_DATA_LENGTH)
	cmds->hci_le_set_data_length = 1;
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_read_suggested_default_data_length = 1;
#endif
	cmds->hci_le_write_suggested_default_data_length = 1;
#endif

#if defined(CONFIG_BT_CTLR_PRIVACY)
	cmds->hci_le_add_device_to_resolving_list = 1;
	cmds->hci_le_remove_device_from_resolving_list = 1;
	cmds->hci_le_clear_resolving_list = 1;
	cmds->hci_le_read_resolving_list_size = 1;
	cmds->hci_le_set_address_resolution_enable = 1;
	cmds->hci_le_set_resolvable_private_address_timeout = 1;
#endif

#if defined(CONFIG_BT_CTLR_DATA_LENGTH)
	cmds->hci_le_read_maximum_data_length = 1;
#endif

#if defined(CONFIG_BT_CTLR_PHY)
	cmds->hci_le_read_phy = 1;
	cmds->hci_le_set_default_phy = 1;
	cmds->hci_le_set_phy = 1;
#endif

#if defined(CONFIG_BT_CTLR_ADV_EXT)
#if defined(CONFIG_BT_BROADCASTER)
	cmds->hci_le_set_advertising_set_random_address = 1;
	cmds->hci_le_set_extended_advertising_parameters = 1;
	cmds->hci_le_set_extended_advertising_parameters_v2 = 1;
	cmds->hci_le_set_extended_advertising_data = 1;
	cmds->hci_le_set_extended_scan_response_data = 1;
	cmds->hci_le_set_extended_advertising_enable = 1;
	cmds->hci_le_read_maximum_advertising_data_length = 1;
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_read_number_of_supported_advertising_sets = 1;
#endif
	cmds->hci_le_remove_advertising_set = 1;
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_clear_advertising_sets = 1;
#endif /* !defined(CONFIG_BT_HCI_HOST) */
#if defined(CONFIG_BT_PER_ADV)
	cmds->hci_le_set_periodic_advertising_parameters = 1;
	cmds->hci_le_set_periodic_advertising_data = 1;
	cmds->hci_le_set_periodic_advertising_enable = 1;
#endif /* CONFIG_BT_PER_ADV*/
#if defined(CONFIG_BT_CTLR_SDC_PAWR_ADV)
	cmds->hci_le_set_periodic_advertising_subevent_data = 1;
	cmds->hci_le_extended_create_connection_v2 = 1;
	cmds->hci_le_set_periodic_advertising_parameters_v2 = 1;
#endif /* CONFIG_BT_CTLR_SDC_PAWR_ADV */
#endif /* CONFIG_BT_BROADCASTER */

#if defined(CONFIG_BT_OBSERVER)
	cmds->hci_le_set_extended_scan_parameters = 1;
	cmds->hci_le_set_extended_scan_enable = 1;
#endif
#if defined(CONFIG_BT_CENTRAL)
	cmds->hci_le_extended_create_connection = 1;
#endif
#if defined(CONFIG_BT_PER_ADV_SYNC)
	cmds->hci_le_periodic_advertising_create_sync = 1;
	cmds->hci_le_periodic_advertising_create_sync_cancel = 1;
	cmds->hci_le_periodic_advertising_terminate_sync = 1;
	cmds->hci_le_add_device_to_periodic_advertiser_list = 1;
	cmds->hci_le_remove_device_from_periodic_advertiser_list = 1;
	cmds->hci_le_clear_periodic_advertiser_list = 1;
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_read_periodic_advertiser_list_size = 1;
#endif
	cmds->hci_le_set_periodic_advertising_receive_enable = 1;
#endif
#if defined(CONFIG_BT_CTLR_SDC_PAWR_SYNC)
	cmds->hci_le_set_periodic_advertising_response_data = 1;
	cmds->hci_le_set_periodic_sync_subevent = 1;
#endif
#endif

#if defined(CONFIG_BT_CTLR_SYNC_TRANSFER_SENDER)
	cmds->hci_le_periodic_advertising_sync_transfer = 1;
	cmds->hci_le_periodic_advertising_set_info_transfer = 1;
#endif

#if defined(CONFIG_BT_CTLR_SYNC_TRANSFER_RECEIVER)
	cmds->hci_le_set_periodic_advertising_sync_transfer_parameters = 1;
	cmds->hci_le_set_default_periodic_advertising_sync_transfer_parameters = 1;
#endif

	cmds->hci_le_read_transmit_power = 1;

#if defined(CONFIG_BT_CTLR_PRIVACY)
	cmds->hci_le_set_privacy_mode = 1;
#endif

#if defined(CONFIG_BT_CTLR_DF_ADV_CTE_TX)
	cmds->hci_le_set_connectionless_cte_transmit_parameters = 1;
	cmds->hci_le_set_connectionless_cte_transmit_enable = 1;
#endif

#if defined(CONFIG_BT_CTLR_DF_CONN_CTE_RSP)
	cmds->hci_le_connection_cte_response_enable = 1;
	cmds->hci_le_set_connection_cte_transmit_parameters = 1;
#endif

#if defined(CONFIG_BT_CTLR_DF)
	cmds->hci_le_read_antenna_information = 1;
#endif

#if defined(CONFIG_BT_CTLR_LE_POWER_CONTROL)
	cmds->hci_le_enhanced_read_transmit_power_level = 1;
	cmds->hci_le_read_remote_transmit_power_level = 1;
	cmds->hci_le_set_transmit_power_reporting_enable = 1;
#endif

#if defined(CONFIG_BT_CTLR_LE_PATH_LOSS_MONITORING)
	cmds->hci_le_set_path_loss_reporting_parameters = 1;
	cmds->hci_le_set_path_loss_reporting_enable = 1;
#endif

#if defined(CONFIG_BT_CTLR_LE_POWER_CONTROL) || defined(CONFIG_BT_CTLR_ADV_EXT)
#if defined(CONFIG_BT_CTLR_SDC_RF_PATH_COMPENSATION)
	cmds->hci_le_read_rf_path_compensation = 1;
	cmds->hci_le_write_rf_path_compensation = 1;
#endif
#endif

#if defined(CONFIG_BT_CTLR_SCA_UPDATE)
	cmds->hci_le_request_peer_sca = 1;
#endif

#if defined(CONFIG_BT_CTLR_SET_HOST_FEATURE)
	cmds->hci_le_set_host_feature = 1;
#if !defined(CONFIG_BT_HCI_HOST)
	cmds->hci_le_set_host_feature_v2 = 1;
#endif
#endif

#if defined(CONFIG_BT_CTLR_CENTRAL_ISO)
	cmds->hci_le_set_cig_parameters = 1;
#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	cmds->hci_le_set_cig_parameters_test = 1;
#endif
	cmds->hci_le_create_cis = 1;
	cmds->hci_le_remove_cig = 1;
#endif

#if defined(CONFIG_BT_CTLR_PERIPHERAL_ISO)
	cmds->hci_le_accept_cis_request = 1;
	cmds->hci_le_reject_cis_request = 1;
	cmds->hci_write_connection_accept_timeout = 1;
	cmds->hci_read_connection_accept_timeout = 1;
#endif

#if defined(CONFIG_BT_CTLR_ADV_ISO)
	cmds->hci_le_create_big = 1;
#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	cmds->hci_le_create_big_test = 1;
#endif
	cmds->hci_le_terminate_big = 1;
#endif

#if defined(CONFIG_BT_CTLR_SYNC_ISO)
	cmds->hci_le_big_create_sync = 1;
	cmds->hci_le_big_terminate_sync = 1;
#endif

#if defined(CONFIG_BT_CTLR_ISO)
	cmds->hci_le_setup_iso_data_path = 1;
	cmds->hci_le_remove_iso_data_path = 1;
#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	cmds->hci_le_iso_test_end = 1;
	cmds->hci_le_iso_read_test_counters = 1;
#endif
	cmds->hci_le_read_iso_link_quality = 1;
#endif

#if defined(CONFIG_BT_CTLR_ISO_TX_BUFFERS)
	cmds->hci_le_read_buffer_size_v2 = 1;
	cmds->hci_le_read_iso_tx_sync = 1;
#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	cmds->hci_le_iso_transmit_test = 1;
#endif
#endif

#if defined(CONFIG_BT_CTLR_ISO_RX_BUFFERS) && defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	cmds->hci_le_iso_receive_test = 1;
#endif

#if defined(CONFIG_BT_CTLR_SUBRATING)
#if defined(CONFIG_BT_CENTRAL)
	cmds->hci_le_set_default_subrate_command = 1;
#endif
	cmds->hci_le_subrate_request_command = 1;
#endif /* CONFIG_BT_CTLR_SUBRATING */
#if defined(CONFIG_BT_CTLR_CHANNEL_SOUNDING)
	cmds->hci_le_cs_read_remote_fae_table = 1;
	cmds->hci_le_cs_write_cached_remote_fae_table = 1;
	cmds->hci_le_cs_create_config = 1;
	cmds->hci_le_cs_remove_config = 1;
	cmds->hci_le_cs_read_local_supported_capabilities = 1;
	cmds->hci_le_cs_read_local_supported_capabilities_v2 = 1;
	cmds->hci_le_cs_read_remote_supported_capabilities = 1;
	cmds->hci_le_cs_write_cached_remote_supported_capabilities = 1;
	cmds->hci_le_cs_write_cached_remote_supported_capabilities_v2 = 1;
	cmds->hci_le_cs_set_security_requirements = 1;
	cmds->hci_le_cs_set_default_security_requirements = 1;
#if defined(CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST)
	cmds->hci_le_cs_test = 1;
	cmds->hci_le_cs_test_end = 1;
#endif /* CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST */
#if defined(CONFIG_BT_CENTRAL)
	cmds->hci_le_cs_security_enable = 1;
#endif /* CONFIG_BT_CENTRAL */
	cmds->hci_le_cs_set_default_settings = 1;
	cmds->hci_le_cs_set_channel_classification = 1;
	cmds->hci_le_cs_set_procedure_parameters = 1;
	cmds->hci_le_cs_procedure_enable = 1;
#endif /* CONFIG_BT_CTLR_CHANNEL_SOUNDING */
#if defined(CONFIG_BT_CTLR_EXTENDED_FEAT_SET)
	cmds->hci_le_read_all_local_supported_features = 1;
	cmds->hci_le_read_all_remote_features = 1;
#endif /* CONFIG_BT_CTLR_EXTENDED_FEAT_SET */
#if defined(CONFIG_BT_CTLR_FRAME_SPACE_UPDATE)
	cmds->hci_le_frame_space_update = 1;
#endif /* CONFIG_BT_CTLR_FRAME_SPACE_UPDATE */
#if defined(CONFIG_BT_CTLR_SHORTER_CONNECTION_INTERVALS)
	cmds->hci_le_connection_rate_request = 1;
#if defined(CONFIG_BT_CENTRAL)
	cmds->hci_le_set_default_rate_parameters = 1;
#endif /* CONFIG_BT_CENTRAL */
	cmds->hci_le_read_minimum_supported_connection_interval = 1;
#endif /* CONFIG_BT_CTLR_SHORTER_CONNECTION_INTERVALS */

#if defined(CONFIG_BT_CTLR_LE_FLUSHABLE_ACL_DATA)
	cmds->hci_read_automatic_flush_timeout = 1;
	cmds->hci_write_automatic_flush_timeout = 1;
#endif /* CONFIG_BT_CTLR_LE_FLUSHABLE_ACL_DATA */

#if defined(CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION)
	cmds->hci_read_afh_channel_assessment_mode = 1;
	cmds->hci_write_afh_channel_assessment_mode = 1;
#endif

#if defined(CONFIG_BT_CTLR_DECISION_BASED_ADV_FILTERING) && defined(CONFIG_BT_BROADCASTER)
	cmds->hci_le_set_decision_data = 1;
#endif

#if defined(CONFIG_BT_CTLR_DECISION_BASED_ADV_FILTERING) && defined(CONFIG_BT_OBSERVER)
	cmds->hci_le_set_decision_instructions = 1;
#endif

#if defined(CONFIG_BT_CTLR_SDC_UTP_HCI)
	cmds->hci_le_utp_send = 1;
#endif

#if defined(CONFIG_BT_CTLR_SDC_UTP_OTA)
	cmds->hci_le_enable_ota_utp_mode = 1;
#endif
}

#if defined(CONFIG_BT_HCI_VS)
static void vs_zephyr_supported_commands(sdc_hci_vs_zephyr_supported_commands_t *cmds)
{
	memset(cmds, 0, sizeof(*cmds));

	cmds->read_version_info = 1;
	cmds->read_supported_commands = 1;

	cmds->write_bd_addr = 1;
	cmds->read_static_addresses = 1;
	cmds->read_key_hierarchy_roots = 1;
#ifdef CONFIG_DT_HAS_NORDIC_NRF_TEMP_ENABLED
	cmds->read_chip_temperature = 1;
#endif

#if defined(CONFIG_BT_CTLR_TX_PWR_DYNAMIC_CONTROL)
	cmds->write_tx_power_level = 1;
	cmds->read_tx_power_level = 1;
#endif /* CONFIG_BT_CTLR_TX_PWR_DYNAMIC_CONTROL */
}
#endif	/* CONFIG_BT_HCI_VS */

static void supported_features(sdc_hci_ip_lmp_features_t *features)
{
	memset(features, 0, sizeof(*features));

	features->bdedr_not_supported = 1;
	features->le_supported = 1;
}

static void le_read_supported_states(uint8_t *buf)
{
	/* Use 2*uint32_t instead of uint64_t to reduce code size. */
	uint32_t states1 = 0U;
	uint32_t states2 = 0U;

#define ST_ADV (BIT(0)  | BIT(1)  | BIT(8)  | BIT(9)  | BIT(12) | \
		BIT(13) | BIT(16) | BIT(17) | BIT(18) | BIT(19) | \
		BIT(20) | BIT(21))

#define ST_SCA (BIT(4)  | BIT(5)  | BIT(8)  | BIT(9)  | BIT(10) | \
		BIT(11) | BIT(12) | BIT(13) | BIT(14) | BIT(15) | \
		BIT(24) | BIT(25) | BIT(26) | \
		BIT(27) | BIT(30) | BIT(31))

#define ST_SCA_INI (BIT(22) | BIT(23))

#define ST_SLA (BIT(2)  | BIT(3)  | BIT(7)  | BIT(10) | BIT(11) | \
		BIT(14) | BIT(15) | BIT(20) | BIT(21) | BIT(26) | \
		BIT(27) | BIT(29) | BIT(30) | BIT(31))

#define ST_SLA2 (BIT(32 - 32) | \
		BIT(33 - 32) | BIT(34 - 32) | BIT(35 - 32) | BIT(36 - 32) | BIT(37 - 32) | \
		BIT(38 - 32) | BIT(39 - 32) | BIT(40 - 32) | BIT(41 - 32))


#define ST_MAS (BIT(6)  | BIT(16) | BIT(17) | BIT(18) | BIT(19) | \
		BIT(22) | BIT(23) | BIT(24) | BIT(25) | BIT(28))

#define ST_MAS2 (BIT(32 - 32) | BIT(33 - 32) | BIT(34 - 32) | BIT(35 - 32) | BIT(36 - 32) | \
		BIT(37 - 32) | BIT(41 - 32))

#if defined(CONFIG_BT_BROADCASTER)
	states1 |= ST_ADV;
#else
	states1 &= ~ST_ADV;
#endif
#if defined(CONFIG_BT_OBSERVER)
	states1 |= ST_SCA;
#else
	states1 &= ~ST_SCA;
#endif
#if defined(CONFIG_BT_PERIPHERAL)
	states1 |= ST_SLA;
	states2 |= ST_SLA2;
#else
	states1 &= ~ST_SLA;
	states2 &= ~ST_SLA2;
#endif
#if defined(CONFIG_BT_CENTRAL)
	states1 |= ST_MAS;
	states2 |= ST_MAS2;
#else
	states1 &= ~ST_MAS;
	states2 &= ~ST_MAS2;
#endif

#if defined(CONFIG_BT_CTLR_SDC_ALLOW_PARALLEL_SCANNING_AND_INITIATING)
	states1 |= ST_SCA_INI;
#else
	states1 &= ~ST_SCA_INI;
#endif
	sys_put_le32(states1, &buf[0]);
	sys_put_le32(states2, &buf[4]);
}

int hci_internal_user_cmd_handler_register(const hci_internal_user_cmd_handler_t handler)
{
	if (user_cmd_handler) {
		return -EAGAIN;
	}

	user_cmd_handler = handler;
	return 0;
}

#if defined(CONFIG_BT_CONN)
static uint8_t link_control_cmd_put(uint8_t const * const cmd)
{
	uint16_t opcode = sys_get_le16(cmd);
	uint8_t const *cmd_params = &cmd[BT_HCI_CMD_HDR_SIZE];

	switch (opcode)	{
	case SDC_HCI_OPCODE_CMD_LC_DISCONNECT:
		return sdc_hci_cmd_lc_disconnect((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LC_READ_REMOTE_VERSION_INFORMATION:
		return sdc_hci_cmd_lc_read_remote_version_information((void *)cmd_params);
	default:
		return BT_HCI_ERR_UNKNOWN_CMD;
	}
}
#endif

static uint8_t controller_and_baseband_cmd_put(uint8_t const * const cmd,
					       uint8_t * const raw_event_out,
					       uint8_t *param_length_out)
{
	uint8_t const *cmd_params = &cmd[BT_HCI_CMD_HDR_SIZE];
	uint16_t opcode = sys_get_le16(cmd);
#if defined(CONFIG_BT_CONN)
	uint8_t * const event_out_params = &raw_event_out[CMD_COMPLETE_MIN_SIZE];
#endif

	switch (opcode)	{
	case SDC_HCI_OPCODE_CMD_CB_SET_EVENT_MASK:
		return sdc_hci_cmd_cb_set_event_mask((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_CB_RESET:
		return sdc_hci_cmd_cb_reset();

#if defined(CONFIG_BT_CONN)
	case SDC_HCI_OPCODE_CMD_CB_READ_TRANSMIT_POWER_LEVEL:
		*param_length_out += sizeof(sdc_hci_cmd_cb_read_transmit_power_level_return_t);
		return sdc_hci_cmd_cb_read_transmit_power_level((void *)cmd_params,
								(void *)event_out_params);
#endif
#if defined(CONFIG_BT_HCI_ACL_FLOW_CONTROL)
	case SDC_HCI_OPCODE_CMD_CB_SET_CONTROLLER_TO_HOST_FLOW_CONTROL:
		return sdc_hci_cmd_cb_set_controller_to_host_flow_control((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_CB_HOST_BUFFER_SIZE:
		return sdc_hci_cmd_cb_host_buffer_size_wrapper((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_LE_ENC) && defined(CONFIG_BT_CTLR_LE_PING)
	case SDC_HCI_OPCODE_CMD_CB_SET_EVENT_MASK_PAGE_2:
		return sdc_hci_cmd_cb_set_event_mask_page_2((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_CB_READ_AUTHENTICATED_PAYLOAD_TIMEOUT:
		*param_length_out +=
				sizeof(sdc_hci_cmd_cb_read_authenticated_payload_timeout_return_t);
		return sdc_hci_cmd_cb_read_authenticated_payload_timeout((void *)cmd_params,
									 (void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_CB_WRITE_AUTHENTICATED_PAYLOAD_TIMEOUT:
		*param_length_out +=
				sizeof(sdc_hci_cmd_cb_write_authenticated_payload_timeout_return_t);
		return sdc_hci_cmd_cb_write_authenticated_payload_timeout((void *)cmd_params,
									  (void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_LE_FLUSHABLE_ACL_DATA)
	case SDC_HCI_OPCODE_CMD_CB_READ_AUTOMATIC_FLUSH_TIMEOUT:
		*param_length_out += sizeof(sdc_hci_cmd_cb_read_automatic_flush_timeout_return_t);
		return sdc_hci_cmd_cb_read_automatic_flush_timeout((void *)cmd_params,
								   (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_CB_WRITE_AUTOMATIC_FLUSH_TIMEOUT:
		*param_length_out += sizeof(sdc_hci_cmd_cb_write_automatic_flush_timeout_return_t);
		return sdc_hci_cmd_cb_write_automatic_flush_timeout((void *)cmd_params,
								    (void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION)
	case SDC_HCI_OPCODE_CMD_CB_READ_AFH_CHANNEL_ASSESSMENT_MODE:
		*param_length_out +=
			sizeof(sdc_hci_cmd_cb_read_afh_channel_assessment_mode_return_t);
		return sdc_hci_cmd_cb_read_afh_channel_assessment_mode((void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_CB_WRITE_AFH_CHANNEL_ASSESSMENT_MODE:
		return sdc_hci_cmd_cb_write_afh_channel_assessment_mode((void *)cmd_params);
#endif

	default:
		return BT_HCI_ERR_UNKNOWN_CMD;
	}
}

static uint8_t info_param_cmd_put(uint8_t const * const cmd,
				 uint8_t * const raw_event_out,
				 uint8_t *param_length_out)
{
	uint8_t * const event_out_params = &raw_event_out[CMD_COMPLETE_MIN_SIZE];
	uint16_t opcode = sys_get_le16(cmd);

	switch (opcode)	{
	case SDC_HCI_OPCODE_CMD_IP_READ_LOCAL_VERSION_INFORMATION:
		*param_length_out += sizeof(sdc_hci_cmd_ip_read_local_version_information_return_t);
		return sdc_hci_cmd_ip_read_local_version_information((void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_IP_READ_LOCAL_SUPPORTED_COMMANDS:
		*param_length_out += sizeof(sdc_hci_cmd_ip_read_local_supported_commands_return_t);
		hci_internal_supported_commands((void *)event_out_params);
		return 0;
	case SDC_HCI_OPCODE_CMD_IP_READ_LOCAL_SUPPORTED_FEATURES:
		*param_length_out += sizeof(sdc_hci_cmd_ip_read_local_supported_features_return_t);
		supported_features((void *)event_out_params);
		return 0;
	case SDC_HCI_OPCODE_CMD_IP_READ_BD_ADDR:
		*param_length_out += sizeof(sdc_hci_cmd_ip_read_bd_addr_return_t);
		return sdc_hci_cmd_ip_read_bd_addr((void *)event_out_params);
	default:
		return BT_HCI_ERR_UNKNOWN_CMD;
	}
}

static uint8_t status_param_cmd_put(uint8_t const * const cmd,
				    uint8_t * const raw_event_out,
				    uint8_t *param_length_out)
{
#if defined(CONFIG_BT_CTLR_CONN_RSSI)
	uint8_t const *cmd_params = &cmd[BT_HCI_CMD_HDR_SIZE];
	uint8_t * const event_out_params = &raw_event_out[CMD_COMPLETE_MIN_SIZE];
#endif
	uint16_t opcode = sys_get_le16(cmd);

	switch (opcode)	{
#if defined(CONFIG_BT_CTLR_CONN_RSSI)
	case SDC_HCI_OPCODE_CMD_SP_READ_RSSI:
		*param_length_out += sizeof(sdc_hci_cmd_sp_read_rssi_return_t);
		return sdc_hci_cmd_sp_read_rssi((void *)cmd_params,
						(void *)event_out_params);
#endif
	default:
		return BT_HCI_ERR_UNKNOWN_CMD;
	}
}

static uint8_t le_controller_cmd_put(uint8_t const * const cmd,
				     uint8_t * const raw_event_out,
				     uint8_t *param_length_out)
{
	uint8_t const *cmd_params = &cmd[BT_HCI_CMD_HDR_SIZE];
	uint8_t * const event_out_params = &raw_event_out[CMD_COMPLETE_MIN_SIZE];
	uint16_t opcode = sys_get_le16(cmd);

	switch (opcode)	{
	case SDC_HCI_OPCODE_CMD_LE_SET_EVENT_MASK:
		return sdc_hci_cmd_le_set_event_mask((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_READ_BUFFER_SIZE:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_buffer_size_return_t);
		return sdc_hci_cmd_le_read_buffer_size((void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_READ_LOCAL_SUPPORTED_FEATURES:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_local_supported_features_return_t);
		return sdc_hci_cmd_le_read_local_supported_features((void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_RANDOM_ADDRESS:
		return sdc_hci_cmd_le_set_random_address((void *)cmd_params);

#if defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_LE_SET_ADV_PARAMS:
		return sdc_hci_cmd_le_set_adv_params((void *)cmd_params);

#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_READ_ADV_PHYSICAL_CHANNEL_TX_POWER:
		*param_length_out +=
				sizeof(sdc_hci_cmd_le_read_adv_physical_channel_tx_power_return_t);
		return sdc_hci_cmd_le_read_adv_physical_channel_tx_power((void *)event_out_params);
#endif

	case SDC_HCI_OPCODE_CMD_LE_SET_ADV_DATA:
		return sdc_hci_cmd_le_set_adv_data((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_SCAN_RESPONSE_DATA:
		return sdc_hci_cmd_le_set_scan_response_data((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_ADV_ENABLE:
		return sdc_hci_cmd_le_set_adv_enable((void *)cmd_params);

#if defined(CONFIG_BT_CTLR_SDC_DATA_RELATED_ADDRESS_CHANGES)
	case SDC_HCI_OPCODE_CMD_LE_SET_DATA_RELATED_ADDRESS_CHANGES:
		return sdc_hci_cmd_le_set_data_related_address_changes((void *)cmd_params);
#endif
#endif

#if defined(CONFIG_BT_OBSERVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_SCAN_PARAMS:
		return sdc_hci_cmd_le_set_scan_params((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_SCAN_ENABLE:
		return sdc_hci_cmd_le_set_scan_enable((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_CREATE_CONN:
		return sdc_hci_cmd_le_create_conn((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_CREATE_CONN_CANCEL:
		return sdc_hci_cmd_le_create_conn_cancel();
#endif

#if defined(CONFIG_BT_CTLR_FILTER_ACCEPT_LIST)
#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_READ_FILTER_ACCEPT_LIST_SIZE:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_filter_accept_list_size_return_t);
		return sdc_hci_cmd_le_read_filter_accept_list_size((void *)event_out_params);
#endif

	case SDC_HCI_OPCODE_CMD_LE_CLEAR_FILTER_ACCEPT_LIST:
		return sdc_hci_cmd_le_clear_filter_accept_list();

	case SDC_HCI_OPCODE_CMD_LE_ADD_DEVICE_TO_FILTER_ACCEPT_LIST:
		return sdc_hci_cmd_le_add_device_to_filter_accept_list((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_REMOVE_DEVICE_FROM_FILTER_ACCEPT_LIST:
		return sdc_hci_cmd_le_remove_device_from_filter_accept_list((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_CONN_UPDATE:
		return sdc_hci_cmd_le_conn_update((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CENTRAL) || defined(CONFIG_BT_CTLR_ADV_EXT) ||                               \
	defined(CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION)
	case SDC_HCI_OPCODE_CMD_LE_SET_HOST_CHANNEL_CLASSIFICATION:
		return sdc_hci_cmd_le_set_host_channel_classification((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CONN)
#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_READ_CHANNEL_MAP:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_channel_map_return_t);
		return sdc_hci_cmd_le_read_channel_map((void *)cmd_params,
						       (void *)event_out_params);
#endif

	case SDC_HCI_OPCODE_CMD_LE_READ_REMOTE_FEATURES:
		return sdc_hci_cmd_le_read_remote_features((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_CRYPTO)
	case SDC_HCI_OPCODE_CMD_LE_ENCRYPT:
		*param_length_out += sizeof(sdc_hci_cmd_le_encrypt_return_t);
		return sdc_hci_cmd_le_encrypt((void *)cmd_params, (void *)event_out_params);
#endif

#if !defined(CONFIG_BT_HOST_CRYPTO_PRNG)
	case SDC_HCI_OPCODE_CMD_LE_RAND:
		*param_length_out += sizeof(sdc_hci_cmd_le_rand_return_t);
		return sdc_hci_cmd_le_rand((void *)event_out_params);
#endif

#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_ENABLE_ENCRYPTION:
		return sdc_hci_cmd_le_enable_encryption((void *)cmd_params);
#endif

#if defined(CONFIG_BT_PERIPHERAL)
	case SDC_HCI_OPCODE_CMD_LE_LONG_TERM_KEY_REQUEST_REPLY:
		*param_length_out += sizeof(sdc_hci_cmd_le_long_term_key_request_reply_return_t);
		return sdc_hci_cmd_le_long_term_key_request_reply((void *)cmd_params,
								  (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_LONG_TERM_KEY_REQUEST_NEGATIVE_REPLY:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_long_term_key_request_negative_reply_return_t);
		return sdc_hci_cmd_le_long_term_key_request_negative_reply(
				(void *)cmd_params,
				(void *)event_out_params);
#endif

	case SDC_HCI_OPCODE_CMD_LE_READ_SUPPORTED_STATES:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_supported_states_return_t);
		le_read_supported_states((void *)event_out_params);
		return 0;

#if defined(CONFIG_BT_CTLR_DATA_LENGTH)
	case SDC_HCI_OPCODE_CMD_LE_SET_DATA_LENGTH:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_data_length_return_t);
		return sdc_hci_cmd_le_set_data_length((void *)cmd_params, (void *)event_out_params);

#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_READ_SUGGESTED_DEFAULT_DATA_LENGTH:
		*param_length_out +=
				sizeof(sdc_hci_cmd_le_read_suggested_default_data_length_return_t);
		return sdc_hci_cmd_le_read_suggested_default_data_length((void *)event_out_params);
#endif

	case SDC_HCI_OPCODE_CMD_LE_WRITE_SUGGESTED_DEFAULT_DATA_LENGTH:
		return sdc_hci_cmd_le_write_suggested_default_data_length((void *)cmd_params);

#endif

#if defined(CONFIG_BT_CTLR_PRIVACY)
	case SDC_HCI_OPCODE_CMD_LE_ADD_DEVICE_TO_RESOLVING_LIST:
		return sdc_hci_cmd_le_add_device_to_resolving_list((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_REMOVE_DEVICE_FROM_RESOLVING_LIST:
		return sdc_hci_cmd_le_remove_device_from_resolving_list((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_CLEAR_RESOLVING_LIST:
		return sdc_hci_cmd_le_clear_resolving_list();

	case SDC_HCI_OPCODE_CMD_LE_READ_RESOLVING_LIST_SIZE:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_resolving_list_size_return_t);
		return sdc_hci_cmd_le_read_resolving_list_size((void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_ADDRESS_RESOLUTION_ENABLE:
		return sdc_hci_cmd_le_set_address_resolution_enable((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_RESOLVABLE_PRIVATE_ADDRESS_TIMEOUT:
		return sdc_hci_cmd_le_set_resolvable_private_address_timeout((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_DATA_LENGTH)
	case SDC_HCI_OPCODE_CMD_LE_READ_MAX_DATA_LENGTH:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_max_data_length_return_t);
		return sdc_hci_cmd_le_read_max_data_length((void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_PHY)
	case SDC_HCI_OPCODE_CMD_LE_READ_PHY:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_phy_return_t);
		return sdc_hci_cmd_le_read_phy((void *)cmd_params, (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_DEFAULT_PHY:
		return sdc_hci_cmd_le_set_default_phy((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_PHY:
		return sdc_hci_cmd_le_set_phy((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_ADV_EXT)
#if defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_LE_SET_ADV_SET_RANDOM_ADDRESS:
		return sdc_hci_cmd_le_set_adv_set_random_address((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_PARAMS_V2:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_ext_adv_params_v2_return_t);
		return sdc_hci_cmd_le_set_ext_adv_params_v2((void *)cmd_params,
							    (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_PARAMS:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_ext_adv_params_return_t);
		return sdc_hci_cmd_le_set_ext_adv_params((void *)cmd_params,
							 (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_DATA:
		return sdc_hci_cmd_le_set_ext_adv_data((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_SCAN_RESPONSE_DATA:
		return sdc_hci_cmd_le_set_ext_scan_response_data((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_ADV_ENABLE:
		return sdc_hci_cmd_le_set_ext_adv_enable((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_READ_MAX_ADV_DATA_LENGTH:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_max_adv_data_length_return_t);
		return sdc_hci_cmd_le_read_max_adv_data_length((void *)event_out_params);

#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_READ_NUMBER_OF_SUPPORTED_ADV_SETS:
		*param_length_out +=
				sizeof(sdc_hci_cmd_le_read_number_of_supported_adv_sets_return_t);
		return sdc_hci_cmd_le_read_number_of_supported_adv_sets((void *)event_out_params);
#endif

	case SDC_HCI_OPCODE_CMD_LE_REMOVE_ADV_SET:
		return sdc_hci_cmd_le_remove_adv_set((void *)cmd_params);

#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_CLEAR_ADV_SETS:
		return sdc_hci_cmd_le_clear_adv_sets();
#endif /* !defined(CONFIG_BT_HCI_HOST) */

#if defined(CONFIG_BT_PER_ADV)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_PARAMS:
		return sdc_hci_cmd_le_set_periodic_adv_params((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_DATA:
		return sdc_hci_cmd_le_set_periodic_adv_data((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_ENABLE:
		return sdc_hci_cmd_le_set_periodic_adv_enable((void *)cmd_params);
#endif /* CONFIG_BT_PER_ADV */

#endif /* CONFIG_BT_BROADCASTER */

#if defined(CONFIG_BT_OBSERVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_SCAN_PARAMS:
		return sdc_hci_cmd_le_set_ext_scan_params((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_EXT_SCAN_ENABLE:
		return sdc_hci_cmd_le_set_ext_scan_enable((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_EXT_CREATE_CONN:
		return sdc_hci_cmd_le_ext_create_conn((void *)cmd_params);
#endif /* CONFIG_BT_CENTRAL */

#if defined(CONFIG_BT_PER_ADV_SYNC)
	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_CREATE_SYNC:
		return sdc_hci_cmd_le_periodic_adv_create_sync((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_CREATE_SYNC_CANCEL:
		return sdc_hci_cmd_le_periodic_adv_create_sync_cancel();

	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_TERMINATE_SYNC:
		return sdc_hci_cmd_le_periodic_adv_terminate_sync((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_ADD_DEVICE_TO_PERIODIC_ADV_LIST:
		return sdc_hci_cmd_le_add_device_to_periodic_adv_list((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_REMOVE_DEVICE_FROM_PERIODIC_ADV_LIST:
		return sdc_hci_cmd_le_remove_device_from_periodic_adv_list((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_CLEAR_PERIODIC_ADV_LIST:
		return sdc_hci_cmd_le_clear_periodic_adv_list();

#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_READ_PERIODIC_ADV_LIST_SIZE:
		*param_length_out +=
				sizeof(sdc_hci_cmd_le_read_periodic_adv_list_size_return_t);
		return sdc_hci_cmd_le_read_periodic_adv_list_size((void *)event_out_params);
#endif /* !defined(CONFIG_BT_HCI_HOST) */
#endif /* CONFIG_BT_PER_ADV_SYNC */
#endif /* CONFIG_BT_CTLR_ADV_EXT */

	case SDC_HCI_OPCODE_CMD_LE_READ_TRANSMIT_POWER:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_transmit_power_return_t);
		return sdc_hci_cmd_le_read_transmit_power((void *)event_out_params);

#if defined(CONFIG_BT_CTLR_PRIVACY)
	case SDC_HCI_OPCODE_CMD_LE_SET_PRIVACY_MODE:
		return sdc_hci_cmd_le_set_privacy_mode((void *)cmd_params);
#endif

#if defined(CONFIG_BT_PER_ADV_SYNC)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_RECEIVE_ENABLE:
		return sdc_hci_cmd_le_set_periodic_adv_receive_enable((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_DF_ADV_CTE_TX)
	case SDC_HCI_OPCODE_CMD_LE_SET_CONNLESS_CTE_TRANSMIT_PARAMS:
		return sdc_hci_cmd_le_set_connless_cte_transmit_params((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_CONNLESS_CTE_TRANSMIT_ENABLE:
		return sdc_hci_cmd_le_set_connless_cte_transmit_enable((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_DF_CONN_CTE_RSP)
	case SDC_HCI_OPCODE_CMD_LE_SET_CONN_CTE_TRANSMIT_PARAMS:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_conn_cte_transmit_params_return_t);
		return sdc_hci_cmd_le_set_conn_cte_transmit_params((void *)cmd_params,
								   (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_CONN_CTE_RESPONSE_ENABLE:
		*param_length_out += sizeof(sdc_hci_cmd_le_conn_cte_response_enable_return_t);
		return sdc_hci_cmd_le_conn_cte_response_enable((void *)cmd_params,
							       (void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_DF)
	case SDC_HCI_OPCODE_CMD_LE_READ_ANTENNA_INFORMATION:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_antenna_information_return_t);
		return sdc_hci_cmd_le_read_antenna_information((void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_LE_POWER_CONTROL)
	case SDC_HCI_OPCODE_CMD_LE_ENHANCED_READ_TRANSMIT_POWER_LEVEL:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_enhanced_read_transmit_power_level_return_t);
		return sdc_hci_cmd_le_enhanced_read_transmit_power_level((void *)cmd_params,
									 (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_READ_REMOTE_TRANSMIT_POWER_LEVEL:
		return sdc_hci_cmd_le_read_remote_transmit_power_level((void *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_TRANSMIT_POWER_REPORTING_ENABLE:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_set_transmit_power_reporting_enable_return_t);
		return sdc_hci_cmd_le_set_transmit_power_reporting_enable((void *)cmd_params,
									  (void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_LE_PATH_LOSS_MONITORING)
	case SDC_HCI_OPCODE_CMD_LE_SET_PATH_LOSS_REPORTING_PARAMS:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_path_loss_reporting_params_return_t);
		return sdc_hci_cmd_le_set_path_loss_reporting_params((void *)cmd_params,
								     (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_PATH_LOSS_REPORTING_ENABLE:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_path_loss_reporting_enable_return_t);
		return sdc_hci_cmd_le_set_path_loss_reporting_enable((void *)cmd_params,
								     (void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_LE_POWER_CONTROL) || defined(CONFIG_BT_CTLR_ADV_EXT)
#if defined(CONFIG_BT_CTLR_SDC_RF_PATH_COMPENSATION)
	case SDC_HCI_OPCODE_CMD_LE_READ_RF_PATH_COMPENSATION:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_rf_path_compensation_return_t);
		return sdc_hci_cmd_le_read_rf_path_compensation((void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_WRITE_RF_PATH_COMPENSATION:
		return sdc_hci_cmd_le_write_rf_path_compensation((void *)cmd_params);
#endif
#endif

#if defined(CONFIG_BT_CTLR_SYNC_TRANSFER_SENDER)
	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_SYNC_TRANSFER:
		*param_length_out += sizeof(sdc_hci_cmd_le_periodic_adv_sync_transfer_return_t);
		return sdc_hci_cmd_le_periodic_adv_sync_transfer((void *)cmd_params,
								 (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_PERIODIC_ADV_SET_INFO_TRANSFER:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_periodic_adv_set_info_transfer_return_t);
		return sdc_hci_cmd_le_periodic_adv_set_info_transfer((void *)cmd_params,
								     (void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_SYNC_TRANSFER_RECEIVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_SYNC_TRANSFER_PARAMS:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_set_periodic_adv_sync_transfer_params_return_t);
		return sdc_hci_cmd_le_set_periodic_adv_sync_transfer_params(
			(void *)cmd_params, (void *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_SET_DEFAULT_PERIODIC_ADV_SYNC_TRANSFER_PARAMS:
		return sdc_hci_cmd_le_set_default_periodic_adv_sync_transfer_params(
			(void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_SCA_UPDATE)
	case SDC_HCI_OPCODE_CMD_LE_REQUEST_PEER_SCA:
		return sdc_hci_cmd_le_request_peer_sca((void *)cmd_params);
#endif

#ifdef CONFIG_BT_CTLR_PERIPHERAL_ISO
	case SDC_HCI_OPCODE_CMD_LE_ACCEPT_CIS_REQUEST:
		return sdc_hci_cmd_le_accept_cis_request(
			(sdc_hci_cmd_le_accept_cis_request_t const *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_REJECT_CIS_REQUEST:
		*param_length_out += sizeof(sdc_hci_cmd_le_reject_cis_request_return_t);
		return sdc_hci_cmd_le_reject_cis_request(
			(sdc_hci_cmd_le_reject_cis_request_t const *)cmd_params,
			(sdc_hci_cmd_le_reject_cis_request_return_t *)event_out_params);
	case SDC_HCI_OPCODE_CMD_CB_READ_CONN_ACCEPT_TIMEOUT:
		*param_length_out += sizeof(sdc_hci_cmd_cb_read_conn_accept_timeout_return_t);
		return sdc_hci_cmd_cb_read_conn_accept_timeout(
			(sdc_hci_cmd_cb_read_conn_accept_timeout_return_t *)event_out_params);
	case SDC_HCI_OPCODE_CMD_CB_WRITE_CONN_ACCEPT_TIMEOUT:
		return sdc_hci_cmd_cb_write_conn_accept_timeout(
			(sdc_hci_cmd_cb_write_conn_accept_timeout_t const *)cmd_params);

#endif /* CONFIG_BT_CTLR_PERIPHERAL_ISO */

#ifdef CONFIG_BT_CTLR_CENTRAL_ISO
	case SDC_HCI_OPCODE_CMD_LE_SET_CIG_PARAMS: {
		sdc_hci_cmd_le_set_cig_params_return_t *p_cig_params_ret =
			(sdc_hci_cmd_le_set_cig_params_return_t *)event_out_params;
		uint8_t status = sdc_hci_cmd_le_set_cig_params(
			(sdc_hci_cmd_le_set_cig_params_t const *)cmd_params, p_cig_params_ret);

		*param_length_out +=
			sizeof(sdc_hci_cmd_le_set_cig_params_return_t) +
			p_cig_params_ret->cis_count *
				sizeof(sdc_hci_le_set_cig_params_output_array_params_t);

		return status;
	}
#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	case SDC_HCI_OPCODE_CMD_LE_SET_CIG_PARAMS_TEST: {
		sdc_hci_cmd_le_set_cig_params_test_return_t *p_cig_params_test_ret =
			(sdc_hci_cmd_le_set_cig_params_test_return_t *)event_out_params;
		uint8_t status = sdc_hci_cmd_le_set_cig_params_test(
			(sdc_hci_cmd_le_set_cig_params_test_t const *)cmd_params,
			p_cig_params_test_ret);

		*param_length_out +=
			sizeof(sdc_hci_cmd_le_set_cig_params_test_return_t) +
			p_cig_params_test_ret->cis_count *
				sizeof(sdc_hci_le_set_cig_params_test_output_array_params_t);

		return status;
	}
#endif /* CONFIG_BT_CTLR_SDC_ISO_TEST */

	case SDC_HCI_OPCODE_CMD_LE_CREATE_CIS:
		return sdc_hci_cmd_le_create_cis((sdc_hci_cmd_le_create_cis_t const *)cmd_params);

	case SDC_HCI_OPCODE_CMD_LE_REMOVE_CIG:
		*param_length_out += sizeof(sdc_hci_cmd_le_remove_cig_return_t);
		return sdc_hci_cmd_le_remove_cig(
			(sdc_hci_cmd_le_remove_cig_t const *)cmd_params,
			(sdc_hci_cmd_le_remove_cig_return_t *)event_out_params);
#endif /* CONFIG_BT_CTLR_CENTRAL_ISO */

#ifdef CONFIG_BT_CTLR_SYNC_ISO
	case SDC_HCI_OPCODE_CMD_LE_BIG_CREATE_SYNC:
		return sdc_hci_cmd_le_big_create_sync(
			(sdc_hci_cmd_le_big_create_sync_t const *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_BIG_TERMINATE_SYNC:
		*param_length_out += sizeof(sdc_hci_cmd_le_big_terminate_sync_return_t);
		return sdc_hci_cmd_le_big_terminate_sync(
			(sdc_hci_cmd_le_big_terminate_sync_t const *)cmd_params,
			(sdc_hci_cmd_le_big_terminate_sync_return_t *)event_out_params);
#endif /* CONFIG_BT_CTLR_SYNC_ISO */

#ifdef CONFIG_BT_CTLR_ADV_ISO
	case SDC_HCI_OPCODE_CMD_LE_CREATE_BIG:
		return sdc_hci_cmd_le_create_big((sdc_hci_cmd_le_create_big_t const *)cmd_params);
#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	case SDC_HCI_OPCODE_CMD_LE_CREATE_BIG_TEST:
		return sdc_hci_cmd_le_create_big_test(
			(sdc_hci_cmd_le_create_big_test_t const *)cmd_params);
#endif
	case SDC_HCI_OPCODE_CMD_LE_TERMINATE_BIG:
		return sdc_hci_cmd_le_terminate_big(
			(sdc_hci_cmd_le_terminate_big_t const *)cmd_params);
#endif /* CONFIG_BT_CTLR_ADV_ISO */

#ifdef CONFIG_BT_CTLR_ISO_TX_BUFFERS
	case SDC_HCI_OPCODE_CMD_LE_READ_BUFFER_SIZE_V2:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_buffer_size_v2_return_t);
		return sdc_hci_cmd_le_read_buffer_size_v2(
			(sdc_hci_cmd_le_read_buffer_size_v2_return_t *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_READ_ISO_TX_SYNC:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_iso_tx_sync_return_t);
		return sdc_hci_cmd_le_read_iso_tx_sync(
			(sdc_hci_cmd_le_read_iso_tx_sync_t const *)cmd_params,
			(sdc_hci_cmd_le_read_iso_tx_sync_return_t *)event_out_params);

#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	case SDC_HCI_OPCODE_CMD_LE_ISO_TRANSMIT_TEST:
		*param_length_out += sizeof(sdc_hci_cmd_le_iso_transmit_test_return_t);
		return sdc_hci_cmd_le_iso_transmit_test(
			(sdc_hci_cmd_le_iso_transmit_test_t const *)cmd_params,
			(sdc_hci_cmd_le_iso_transmit_test_return_t *)event_out_params);
#endif /* CONFIG_BT_CTLR_SDC_ISO_TEST */
#endif /* CONFIG_BT_CTLR_ISO_TX_BUFFERS */

#if defined(CONFIG_BT_CTLR_ISO_RX_BUFFERS) && defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	case SDC_HCI_OPCODE_CMD_LE_ISO_RECEIVE_TEST:
		*param_length_out += sizeof(sdc_hci_cmd_le_iso_receive_test_return_t);
		return sdc_hci_cmd_le_iso_receive_test(
			(sdc_hci_cmd_le_iso_receive_test_t const *)cmd_params,
			(sdc_hci_cmd_le_iso_receive_test_return_t *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_ISO)
#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	case SDC_HCI_OPCODE_CMD_LE_ISO_READ_TEST_COUNTERS:
		*param_length_out += sizeof(sdc_hci_cmd_le_iso_read_test_counters_return_t);
		return sdc_hci_cmd_le_iso_read_test_counters(
			(sdc_hci_cmd_le_iso_read_test_counters_t const *)cmd_params,
			(sdc_hci_cmd_le_iso_read_test_counters_return_t *)event_out_params);
#endif /* CONFIG_BT_CTLR_SDC_ISO_TEST */

	case SDC_HCI_OPCODE_CMD_LE_SETUP_ISO_DATA_PATH:
		*param_length_out += sizeof(sdc_hci_cmd_le_setup_iso_data_path_return_t);
		return sdc_hci_cmd_le_setup_iso_data_path(
			(sdc_hci_cmd_le_setup_iso_data_path_t const *)cmd_params,
			(sdc_hci_cmd_le_setup_iso_data_path_return_t *)event_out_params);

	case SDC_HCI_OPCODE_CMD_LE_REMOVE_ISO_DATA_PATH:
		*param_length_out += sizeof(sdc_hci_cmd_le_remove_iso_data_path_return_t);
		return sdc_hci_cmd_le_remove_iso_data_path(
			(sdc_hci_cmd_le_remove_iso_data_path_t const *)cmd_params,
			(sdc_hci_cmd_le_remove_iso_data_path_return_t *)event_out_params);

#if defined(CONFIG_BT_CTLR_SDC_ISO_TEST)
	case SDC_HCI_OPCODE_CMD_LE_ISO_TEST_END:
		*param_length_out += sizeof(sdc_hci_cmd_le_iso_test_end_return_t);
		return sdc_hci_cmd_le_iso_test_end(
			(sdc_hci_cmd_le_iso_test_end_t const *)cmd_params,
			(sdc_hci_cmd_le_iso_test_end_return_t *)event_out_params);
#endif /* CONFIG_BT_CTLR_SDC_ISO_TEST */

	case SDC_HCI_OPCODE_CMD_LE_READ_ISO_LINK_QUALITY:
		*param_length_out += sizeof(sdc_hci_cmd_le_read_iso_link_quality_return_t);
		uint8_t ret = sdc_hci_cmd_le_read_iso_link_quality(
			(sdc_hci_cmd_le_read_iso_link_quality_t const *)cmd_params,
			(sdc_hci_cmd_le_read_iso_link_quality_return_t *)event_out_params);

		return ret;
#endif /* CONFIG_BT_CTLR_ISO */

#if defined(CONFIG_BT_CTLR_SET_HOST_FEATURE)
	case SDC_HCI_OPCODE_CMD_LE_SET_HOST_FEATURE:
		return sdc_hci_cmd_le_set_host_feature(
			(sdc_hci_cmd_le_set_host_feature_t const *)cmd_params);
#if !defined(CONFIG_BT_HCI_HOST)
	case SDC_HCI_OPCODE_CMD_LE_SET_HOST_FEATURE_V2:
		return sdc_hci_cmd_le_set_host_feature_v2(
			(sdc_hci_cmd_le_set_host_feature_v2_t const *)cmd_params);
#endif
#endif

#if defined(CONFIG_BT_CTLR_SDC_PAWR_ADV)
	case SDC_HCI_OPCODE_CMD_LE_EXT_CREATE_CONN_V2:
		return sdc_hci_cmd_le_ext_create_conn_v2((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_PARAMS_V2:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_periodic_adv_params_v2_return_t);
		return sdc_hci_cmd_le_set_periodic_adv_params_v2((void *)cmd_params,
								 (void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_SUBEVENT_DATA:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_periodic_adv_subevent_data_return_t);
		return sdc_hci_cmd_le_set_periodic_adv_subevent_data((void *)cmd_params,
								     (void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_SDC_PAWR_SYNC)
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_ADV_RESPONSE_DATA:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_periodic_adv_response_data_return_t);
		return sdc_hci_cmd_le_set_periodic_adv_response_data((void *)cmd_params,
									(void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_SET_PERIODIC_SYNC_SUBEVENT:
		*param_length_out += sizeof(sdc_hci_cmd_le_set_periodic_sync_subevent_return_t);
		return sdc_hci_cmd_le_set_periodic_sync_subevent((void *)cmd_params,
									(void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_SUBRATING)
#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_SET_DEFAULT_SUBRATE:
		return sdc_hci_cmd_le_set_default_subrate((void *)cmd_params);
#endif
	case SDC_HCI_OPCODE_CMD_LE_SUBRATE_REQUEST:
		return sdc_hci_cmd_le_subrate_request((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_SUBRATING */

#if defined(CONFIG_BT_CTLR_DECISION_BASED_ADV_FILTERING) && defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_LE_SET_DECISION_DATA:
		return sdc_hci_cmd_le_set_decision_data((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_DECISION_BASED_ADV_FILTERING) && defined(CONFIG_BT_OBSERVER)
	case SDC_HCI_OPCODE_CMD_LE_SET_DECISION_INSTRUCTIONS:
		return sdc_hci_cmd_le_set_decision_instructions((void *)cmd_params);
#endif

#if defined(CONFIG_BT_CTLR_CHANNEL_SOUNDING)
	case SDC_HCI_OPCODE_CMD_LE_CS_READ_LOCAL_SUPPORTED_CAPABILITIES:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_cs_read_local_supported_capabilities_return_t);
		return sdc_hci_cmd_le_cs_read_local_supported_capabilities(
			(void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_READ_REMOTE_SUPPORTED_CAPABILITIES:
		return sdc_hci_cmd_le_cs_read_remote_supported_capabilities((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_WRITE_CACHED_REMOTE_SUPPORTED_CAPABILITIES:
		*param_length_out += sizeof(
			sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_return_t);
		return sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities(
			(void *)cmd_params, (void *)event_out_params);
#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_CS_SECURITY_ENABLE:
		return sdc_hci_cmd_le_cs_security_enable((void *)cmd_params);
#endif /* CONFIG_BT_CENTRAL */
	case SDC_HCI_OPCODE_CMD_LE_CS_SET_DEFAULT_SETTINGS:
		*param_length_out += sizeof(sdc_hci_cmd_le_cs_set_default_settings_return_t);
		return sdc_hci_cmd_le_cs_set_default_settings((void *)cmd_params,
							(void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_READ_REMOTE_FAE_TABLE:
		return sdc_hci_cmd_le_cs_read_remote_fae_table((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_WRITE_CACHED_REMOTE_FAE_TABLE:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_cs_write_cached_remote_fae_table_return_t);
		return sdc_hci_cmd_le_cs_write_cached_remote_fae_table((void *)cmd_params,
							(void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_CREATE_CONFIG:
		return sdc_hci_cmd_le_cs_create_config((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_REMOVE_CONFIG:
		return sdc_hci_cmd_le_cs_remove_config((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_SET_CHANNEL_CLASSIFICATION:
		return sdc_hci_cmd_le_cs_set_channel_classification((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_SET_PROCEDURE_PARAMS:
		*param_length_out += sizeof(sdc_hci_cmd_le_cs_set_procedure_params_return_t);
		return sdc_hci_cmd_le_cs_set_procedure_params((void *)cmd_params,
							(void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_PROCEDURE_ENABLE:
		return sdc_hci_cmd_le_cs_procedure_enable((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_READ_LOCAL_SUPPORTED_CAPABILITIES_V2:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_cs_read_local_supported_capabilities_v2_return_t);
		return sdc_hci_cmd_le_cs_read_local_supported_capabilities_v2(
			(void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_WRITE_CACHED_REMOTE_SUPPORTED_CAPABILITIES_V2:
		*param_length_out += sizeof(
			sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_v2_return_t);
		return sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_v2(
			(void *)cmd_params, (void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_SET_SECURITY_REQUIREMENTS:
		*param_length_out += sizeof(
			sdc_hci_cmd_le_cs_set_security_requirements_return_t);
		return sdc_hci_cmd_le_cs_set_security_requirements(
			(void *)cmd_params, (void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_SET_DEFAULT_SECURITY_REQUIREMENTS:
		return sdc_hci_cmd_le_cs_set_default_security_requirements((void *)cmd_params);
#if defined(CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST)
	case SDC_HCI_OPCODE_CMD_LE_CS_TEST:
		return sdc_hci_cmd_le_cs_test((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_CS_TEST_END:
		return sdc_hci_cmd_le_cs_test_end();
#endif /* CONFIG_BT_CTLR_CHANNEL_SOUNDING_TEST */
#endif /* CONFIG_BT_CTLR_CHANNEL_SOUNDING */

#if defined(CONFIG_BT_CTLR_EXTENDED_FEAT_SET)
	case SDC_HCI_OPCODE_CMD_LE_READ_ALL_REMOTE_FEATURES:
		return sdc_hci_cmd_le_read_all_remote_features((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_READ_ALL_LOCAL_SUPPORTED_FEATURES:
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_read_all_local_supported_features_return_t);
		return sdc_hci_cmd_le_read_all_local_supported_features(
			(void *)event_out_params);
#endif /* CONFIG_BT_CTLR_EXTENDED_FEAT_SET */

#if defined(CONFIG_BT_CTLR_FRAME_SPACE_UPDATE)
	case SDC_HCI_OPCODE_CMD_LE_FRAME_SPACE_UPDATE:
		return sdc_hci_cmd_le_frame_space_update((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_FRAME_SPACE_UPDATE */

#if defined(CONFIG_BT_CTLR_SHORTER_CONNECTION_INTERVALS)
	case SDC_HCI_OPCODE_CMD_LE_CONN_RATE_REQUEST:
		return sdc_hci_cmd_le_conn_rate_request((void *)cmd_params);
#if defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_LE_SET_DEFAULT_RATE_PARAMS:
		return sdc_hci_cmd_le_set_default_rate_params((void *)cmd_params);
#endif /* CONFIG_BT_CENTRAL */
	case SDC_HCI_OPCODE_CMD_LE_READ_MIN_SUPPORTED_CONN_INTERVAL: {
		uint8_t status =
			sdc_hci_cmd_le_read_min_supported_conn_interval((void *)event_out_params);
		*param_length_out +=
			sizeof(sdc_hci_cmd_le_read_min_supported_conn_interval_return_t);
		if (status == BT_HCI_ERR_SUCCESS) {
			*param_length_out +=
				((sdc_hci_cmd_le_read_min_supported_conn_interval_return_t *)
					 event_out_params)
					->num_groups *
				sizeof(sdc_hci_le_read_min_supported_conn_interval_group_t);
		}
		return status;
	}
#endif /* CONFIG_BT_CTLR_SHORTER_CONNECTION_INTERVALS */

#if defined(CONFIG_BT_CTLR_DTM_HCI)
	case SDC_HCI_OPCODE_CMD_LE_RECEIVER_TEST_V1:
		return sdc_hci_cmd_le_receiver_test_v1((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_RECEIVER_TEST_V2:
		return sdc_hci_cmd_le_receiver_test_v2((void *)cmd_params);
#if defined(CONFIG_BT_CTLR_DTM_HCI_RX_V3)
	case SDC_HCI_OPCODE_CMD_LE_RECEIVER_TEST_V3:
		return sdc_hci_cmd_le_receiver_test_v3((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_DTM_HCI_RX_V3 */
	case SDC_HCI_OPCODE_CMD_LE_TRANSMITTER_TEST_V1:
		return sdc_hci_cmd_le_transmitter_test_v1((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_LE_TRANSMITTER_TEST_V2:
		return sdc_hci_cmd_le_transmitter_test_v2((void *)cmd_params);
#if defined(CONFIG_BT_CTLR_DTM_HCI_TX_V3)
	case SDC_HCI_OPCODE_CMD_LE_TRANSMITTER_TEST_V3:
		return sdc_hci_cmd_le_transmitter_test_v3((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_DTM_HCI_TX_V3 */
#if defined(CONFIG_BT_CTLR_DTM_HCI_TX_V4)
	case SDC_HCI_OPCODE_CMD_LE_TRANSMITTER_TEST_V4:
		return sdc_hci_cmd_le_transmitter_test_v4((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_DTM_HCI_TX_V4 */
	case SDC_HCI_OPCODE_CMD_LE_TEST_END:
		*param_length_out += sizeof(sdc_hci_cmd_le_test_end_return_t);
		return sdc_hci_cmd_le_test_end((void *)event_out_params);
#endif /* CONFIG_BT_CTLR_DTM_HCI */

#if defined(CONFIG_BT_CTLR_SDC_UTP_OTA)
	case SDC_HCI_OPCODE_CMD_LE_ENABLE_UTP_OTA:
		return sdc_hci_cmd_le_enable_utp_ota((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_SDC_UTP_OTA */

#if defined(CONFIG_BT_CTLR_SDC_UTP_HCI)
	case SDC_HCI_OPCODE_CMD_LE_UTP_SEND:
		return sdc_hci_cmd_le_utp_send((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_SDC_UTP_HCI */

	default:
		return BT_HCI_ERR_UNKNOWN_CMD;
	}
}

#if defined(CONFIG_BT_HCI_VS)
static uint8_t vs_cmd_put(uint8_t const *const cmd, uint8_t *const raw_event_out,
			  uint8_t *param_length_out)
{
	uint8_t const *cmd_params = &cmd[BT_HCI_CMD_HDR_SIZE];
	uint8_t *const event_out_params = &raw_event_out[CMD_COMPLETE_MIN_SIZE];
	uint16_t opcode = sys_get_le16(cmd);

	switch (opcode) {
	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_READ_VERSION_INFO:
		*param_length_out += sizeof(sdc_hci_cmd_vs_zephyr_read_version_info_return_t);
		return sdc_hci_cmd_vs_zephyr_read_version_info((void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_READ_SUPPORTED_COMMANDS:
		*param_length_out += sizeof(sdc_hci_cmd_vs_zephyr_read_supported_commands_return_t);
		vs_zephyr_supported_commands((void *)event_out_params);
		return 0;

	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_READ_STATIC_ADDRESSES:
		/* We always return one entry */
		*param_length_out += sizeof(sdc_hci_cmd_vs_zephyr_read_static_addresses_return_t);
		*param_length_out += sizeof(sdc_hci_vs_zephyr_static_address_t);
		return sdc_hci_cmd_vs_zephyr_read_static_addresses((void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_READ_KEY_HIERARCHY_ROOTS:
		*param_length_out +=
			sizeof(sdc_hci_cmd_vs_zephyr_read_key_hierarchy_roots_return_t);
		return sdc_hci_cmd_vs_zephyr_read_key_hierarchy_roots((void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_WRITE_BD_ADDR:
		return sdc_hci_cmd_vs_zephyr_write_bd_addr((void *)cmd_params);

#if defined(CONFIG_DT_HAS_NORDIC_NRF_TEMP_ENABLED)
	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_READ_CHIP_TEMP:
		*param_length_out += sizeof(sdc_hci_cmd_vs_zephyr_read_chip_temp_return_t);
		return sdc_hci_cmd_vs_zephyr_read_chip_temp((void *)event_out_params);
#endif

#if defined(CONFIG_BT_CTLR_TX_PWR_DYNAMIC_CONTROL)
	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_WRITE_TX_POWER:
		*param_length_out += sizeof(sdc_hci_cmd_vs_zephyr_write_tx_power_return_t);
		return sdc_hci_cmd_vs_zephyr_write_tx_power((void *)cmd_params,
							    (void *)event_out_params);
	case SDC_HCI_OPCODE_CMD_VS_ZEPHYR_READ_TX_POWER:
		*param_length_out += sizeof(sdc_hci_cmd_vs_zephyr_read_tx_power_return_t);
		return sdc_hci_cmd_vs_zephyr_read_tx_power((void *)cmd_params,
							   (void *)event_out_params);
#endif /* CONFIG_BT_CTLR_TX_PWR_DYNAMIC_CONTROL */
#if CONFIG_BT_CTLR_SDC_LLPM
	case SDC_HCI_OPCODE_CMD_VS_LLPM_MODE_SET:
		return sdc_hci_cmd_vs_llpm_mode_set((void *)cmd_params);
#ifdef CONFIG_BT_CENTRAL
	case SDC_HCI_OPCODE_CMD_VS_CONN_UPDATE:
		return sdc_hci_cmd_vs_conn_update((void *)cmd_params);
#endif /* CONFIG_BT_CENTRAL */
#endif /* CONFIG_BT_CTLR_SDC_LLPM */
#ifdef CONFIG_BT_CONN
	case SDC_HCI_OPCODE_CMD_VS_CONN_EVENT_EXTEND:
		return sdc_hci_cmd_vs_conn_event_extend((void *)cmd_params);
#endif /* CONFIG_BT_CONN */
#ifdef CONFIG_BT_CTLR_SDC_QOS_CONN_EVENT_REPORT
	case SDC_HCI_OPCODE_CMD_VS_QOS_CONN_EVENT_REPORT_ENABLE:
		return sdc_hci_cmd_vs_qos_conn_event_report_enable((void *)cmd_params);
#endif /* CONFIG_BT_CTLR_SDC_QOS_CONN_EVENT_REPORT */
#ifdef CONFIG_BT_CTLR_SDC_QOS_CHANNEL_SURVEY
	case SDC_HCI_OPCODE_CMD_VS_QOS_CHANNEL_SURVEY_ENABLE:
		return sdc_hci_cmd_vs_qos_channel_survey_enable((void *)cmd_params);
#endif
#ifdef CONFIG_BT_CONN
	case SDC_HCI_OPCODE_CMD_VS_EVENT_LENGTH_SET:
		return sdc_hci_cmd_vs_event_length_set((void *)cmd_params);
#endif /* CONFIG_BT_CONN */
#ifdef CONFIG_BT_PERIPHERAL
	case SDC_HCI_OPCODE_CMD_VS_PERIPHERAL_LATENCY_MODE_SET:
		return sdc_hci_cmd_vs_peripheral_latency_mode_set((void *)cmd_params);
#endif
#if defined(CONFIG_BT_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_VS_SET_ADV_RANDOMNESS:
		return sdc_hci_cmd_vs_set_adv_randomness((void *)cmd_params);
#endif
#if defined(CONFIG_BT_CTLR_LE_POWER_CONTROL)
	case SDC_HCI_OPCODE_CMD_VS_WRITE_REMOTE_TX_POWER:
		return sdc_hci_cmd_vs_write_remote_tx_power((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_VS_SET_POWER_CONTROL_REQUEST_PARAMS:
		return sdc_hci_cmd_vs_set_power_control_request_params((void *)cmd_params);
#if defined(CONFIG_BT_CTLR_SDC_LE_POWER_CONTROL_EXT)
	case SDC_HCI_OPCODE_CMD_VS_POWER_CONTROL_EXT_COMMAND:
		return sdc_hci_cmd_vs_power_control_ext_command(
			(sdc_hci_cmd_vs_power_control_ext_command_t const *)cmd_params,
			event_out_params,
			param_length_out);
#endif /* CONFIG_BT_CTLR_SDC_LE_POWER_CONTROL_EXT */
	case SDC_HCI_OPCODE_CMD_VS_READ_AVERAGE_RSSI:
		*param_length_out += sizeof(sdc_hci_cmd_vs_read_average_rssi_return_t);
		return sdc_hci_cmd_vs_read_average_rssi((void *)cmd_params,
							(void *)event_out_params);
#endif
#ifdef CONFIG_BT_CENTRAL
	case SDC_HCI_OPCODE_CMD_VS_CENTRAL_ACL_EVENT_SPACING_SET:
		return sdc_hci_cmd_vs_central_acl_event_spacing_set((void *)cmd_params);
	case SDC_HCI_OPCODE_CMD_VS_COMPAT_MODE_WINDOW_OFFSET_SET:
		return sdc_hci_cmd_vs_compat_mode_window_offset_set((void *)cmd_params);
#endif
#if defined(CONFIG_BT_CTLR_SDC_EVENT_TRIGGER)
	case SDC_HCI_OPCODE_CMD_VS_SET_EVENT_START_TASK:
		return sdc_hci_cmd_vs_set_event_start_task((void *)cmd_params);
#endif
#if defined(CONFIG_BT_CONN)
	case SDC_HCI_OPCODE_CMD_VS_GET_NEXT_CONN_EVENT_COUNTER:
		*param_length_out += sizeof(sdc_hci_cmd_vs_get_next_conn_event_counter_return_t);
		return sdc_hci_cmd_vs_get_next_conn_event_counter((void *)cmd_params,
							    (void *)event_out_params);
#endif
#if defined(CONFIG_BT_CTLR_SDC_PAWR_ADV)
	case SDC_HCI_OPCODE_CMD_VS_ALLOW_PARALLEL_CONNECTION_ESTABLISHMENTS:
		return sdc_hci_cmd_vs_allow_parallel_connection_establishments((void *)cmd_params);
#endif
#if defined(CONFIG_BT_CONN)
	case SDC_HCI_OPCODE_CMD_VS_MIN_VAL_OF_MAX_ACL_TX_PAYLOAD_SET:
		return sdc_hci_cmd_vs_min_val_of_max_acl_tx_payload_set((void *)cmd_params);
#if defined(CONFIG_BT_CTLR_SDC_MIN_CONN_EVENT_LENGTH_MODE)
	case SDC_HCI_OPCODE_CMD_VS_MIN_CONN_EVENT_LENGTH_MODE_ENABLE:
		return sdc_hci_cmd_vs_min_conn_event_length_mode_enable((void *)cmd_params);
#endif
#endif
#if defined(CONFIG_BT_CTLR_ISO_TX_BUFFERS)
	case SDC_HCI_OPCODE_CMD_VS_ISO_READ_TX_TIMESTAMP:
		*param_length_out += sizeof(sdc_hci_cmd_vs_iso_read_tx_timestamp_return_t);
		return sdc_hci_cmd_vs_iso_read_tx_timestamp(
			(sdc_hci_cmd_vs_iso_read_tx_timestamp_t const *)cmd_params,
			(sdc_hci_cmd_vs_iso_read_tx_timestamp_return_t *)event_out_params);
#endif /* CONFIG_BT_CTLR_ISO_TX_BUFFERS */
#if defined(CONFIG_BT_ISO_BROADCASTER)
	case SDC_HCI_OPCODE_CMD_VS_BIG_RESERVED_TIME_SET:
		return sdc_hci_cmd_vs_big_reserved_time_set(
			(sdc_hci_cmd_vs_big_reserved_time_set_t const *)cmd_params);
#endif
#if defined(CONFIG_BT_CTLR_CONN_ISO)
	case SDC_HCI_OPCODE_CMD_VS_CIG_RESERVED_TIME_SET:
		return sdc_hci_cmd_vs_cig_reserved_time_set(
			(sdc_hci_cmd_vs_cig_reserved_time_set_t const *)cmd_params);
	case SDC_HCI_OPCODE_CMD_VS_CIS_SUBEVENT_LENGTH_SET:
		return sdc_hci_cmd_vs_cis_subevent_length_set(
			(sdc_hci_cmd_vs_cis_subevent_length_set_t const *)cmd_params);
#endif

#if defined(CONFIG_BT_OBSERVER)
	case SDC_HCI_OPCODE_CMD_VS_SCAN_CHANNEL_MAP_SET:
		return sdc_hci_cmd_vs_scan_channel_map_set(
			(sdc_hci_cmd_vs_scan_channel_map_set_t const *)cmd_params);
#if defined(CONFIG_BT_CTLR_ADV_EXT)
	case SDC_HCI_OPCODE_CMD_VS_SCAN_ACCEPT_EXT_ADV_PACKETS_SET:
		return sdc_hci_cmd_vs_scan_accept_ext_adv_packets_set(
			(sdc_hci_cmd_vs_scan_accept_ext_adv_packets_set_t const *)cmd_params);
	case SDC_HCI_OPCODE_CMD_VS_SET_ROLE_PRIORITY:
		return sdc_hci_cmd_vs_set_role_priority(
			(sdc_hci_cmd_vs_set_role_priority_t const *) cmd_params);
#endif /* CONFIG_BT_CTLR_ADV_EXT */
#endif /* CONFIG_BT_OBSERVER */
#if defined(CONFIG_BT_CTLR_SDC_CONN_ANCHOR_POINT_REPORT)
	case SDC_HCI_OPCODE_CMD_VS_CONN_ANCHOR_POINT_UPDATE_EVENT_REPORT_ENABLE:
		return sdc_hci_cmd_vs_conn_anchor_point_update_event_report_enable(
		(sdc_hci_cmd_vs_conn_anchor_point_update_event_report_enable_t const *)cmd_params);
#endif
#if defined(CONFIG_BT_CTLR_CHANNEL_CLASSIFICATION) && defined(CONFIG_BT_CENTRAL)
	case SDC_HCI_OPCODE_CMD_VS_CHANNEL_REPORTING_ENABLE:
		return sdc_hci_cmd_vs_channel_reporting_enable(
			(sdc_hci_cmd_vs_channel_reporting_enable_t const *)cmd_params);
#endif
#if defined(CONFIG_BT_PER_ADV)
	case SDC_HCI_OPCODE_CMD_VS_ENABLE_PERIODIC_ADV_EVENT_COUNTER_REPORTS:
		return sdc_hci_cmd_vs_enable_periodic_adv_event_counter_reports(
		(sdc_hci_cmd_vs_enable_periodic_adv_event_counter_reports_t const *)cmd_params);
#endif
#if defined(CONFIG_BT_CTLR_DTM_HCI)
#if defined(CONFIG_BT_HCI_SUPPORT_DEPRECATED_COMMANDS)
	case SDC_HCI_OPCODE_CMD_VS_TRANSMITTER_CARRIER_TEST:
		/* This command is deprecated and will be removed in the future.
		 * Use the Transmitter Carrier Test subcommand of the VS DTM command instead.
		 */
		return sdc_hci_cmd_vs_transmitter_carrier_test(
			(sdc_hci_cmd_vs_transmitter_carrier_test_t const *)cmd_params);
#endif /* CONFIG_BT_HCI_SUPPORT_DEPRECATED_COMMANDS */
	case SDC_HCI_OPCODE_CMD_VS_DTM_COMMAND:
		return sdc_hci_cmd_vs_dtm_command(
			(sdc_hci_cmd_vs_dtm_command_t const *)cmd_params,
			event_out_params,
			param_length_out);
#endif
	default:
		return BT_HCI_ERR_UNKNOWN_CMD;
	}
}
#endif /* CONFIG_BT_HCI_VS */

static void cmd_put(uint8_t *cmd_in, uint8_t * const raw_event_out)
{
	uint8_t status = BT_HCI_ERR_UNKNOWN_CMD;
	uint16_t opcode = sys_get_le16(cmd_in);
	bool generate_command_status_event;

	/* Assume command complete */
	uint8_t return_param_length = sizeof(struct bt_hci_evt_cmd_complete)
				      + sizeof(struct bt_hci_evt_cc_status);

	if (user_cmd_handler) {
		status = user_cmd_handler(cmd_in,
					  raw_event_out,
					  &return_param_length,
					  &generate_command_status_event);
	}

	STRUCT_SECTION_FOREACH(hci_internal_user_extension_handler, handler)
	{
		if (handler->hci_handler) {
			status = handler->hci_handler(cmd_in, raw_event_out, &return_param_length,
						      &generate_command_status_event);
			if (status != BT_HCI_ERR_UNKNOWN_CMD) {
				break;
			}
		}
	}

	if (status == BT_HCI_ERR_UNKNOWN_CMD) {

		switch (BT_OGF(opcode)) {
#if defined(CONFIG_BT_CONN)
		case BT_OGF_LINK_CTRL:
			status = link_control_cmd_put(cmd_in);
			break;
#endif
		case BT_OGF_BASEBAND:
			status = controller_and_baseband_cmd_put(cmd_in,
								 raw_event_out,
								 &return_param_length);
			break;
		case BT_OGF_INFO:
			status = info_param_cmd_put(cmd_in,
						    raw_event_out,
						    &return_param_length);
			break;
		case BT_OGF_STATUS:
			status = status_param_cmd_put(cmd_in,
						      raw_event_out,
						      &return_param_length);
			break;
		case BT_OGF_LE:
			status = le_controller_cmd_put(cmd_in,
						       raw_event_out,
						       &return_param_length);
			break;
#if defined(CONFIG_BT_HCI_VS)
		case BT_OGF_VS:
			status = vs_cmd_put(cmd_in,
					    raw_event_out,
					    &return_param_length);
			break;
#endif
		default:
			status = BT_HCI_ERR_UNKNOWN_CMD;
			break;
		}

		generate_command_status_event = !command_generates_command_complete_event(opcode);
	}

	if (generate_command_status_event ||
	    (status == BT_HCI_ERR_UNKNOWN_CMD))	{
		encode_command_status(raw_event_out, opcode, status);
	} else {
		encode_command_complete_header(raw_event_out, opcode, return_param_length, status);
	}
}

int hci_internal_cmd_put(uint8_t *cmd_in)
{
	uint16_t opcode = sys_get_le16(cmd_in);

#if defined(CONFIG_BT_HCI_ACL_FLOW_CONTROL)
	if (opcode == SDC_HCI_OPCODE_CMD_CB_HOST_NUMBER_OF_COMPLETED_PACKETS) {
		if (num_completed_packet_command_status != 0) {
			/* Previous command returned error, still
			 * waiting for command complete to be raised
			 */
			return -NRF_EPERM;
		}

		uint8_t status = sdc_hci_cmd_cb_host_number_of_completed_packets(
			(void *)&cmd_in[BT_HCI_CMD_HDR_SIZE]);

		num_completed_packet_command_status = status;
		return 0;
	}
#endif /* CONFIG_BT_HCI_ACL_FLOW_CONTROL */

	if (cmd_complete_or_status.occurred) {
		return -NRF_EPERM;
	}

	if ((((struct bt_hci_cmd_hdr *)cmd_in)->param_len + BT_HCI_CMD_HDR_SIZE)
		> HCI_CMD_PACKET_MAX_SIZE) {
		return -EINVAL;
	}

	if (!IS_ENABLED(CONFIG_BT_CTLR_ADV_EXT)) {
		cmd_put(cmd_in, &cmd_complete_or_status.raw_event[0]);
	} else if (!check_and_handle_is_host_using_legacy_and_extended_commands(cmd_in, opcode)) {
		cmd_put(cmd_in, &cmd_complete_or_status.raw_event[0]);
	}

	cmd_complete_or_status.occurred = true;

	return 0;
}

int hci_internal_msg_get(uint8_t *msg_out, sdc_hci_msg_type_t *msg_type_out)
{
#if defined(CONFIG_BT_HCI_ACL_FLOW_CONTROL)
	if (num_completed_packet_command_status != 0) {
		*msg_type_out = SDC_HCI_MSG_TYPE_EVT;
		uint8_t param_length = sizeof(struct bt_hci_evt_cmd_complete)
							+ sizeof(struct bt_hci_evt_cc_status);
		encode_command_complete_header(msg_out,
			SDC_HCI_OPCODE_CMD_CB_HOST_NUMBER_OF_COMPLETED_PACKETS,
			param_length,
			num_completed_packet_command_status);

		num_completed_packet_command_status = 0;
		return 0;
	}
#endif /* CONFIG_BT_HCI_ACL_FLOW_CONTROL */

	if (cmd_complete_or_status.occurred) {
		struct bt_hci_evt_hdr *evt_hdr = (void *)&cmd_complete_or_status.raw_event[0];

		memcpy(msg_out,
					 &cmd_complete_or_status.raw_event[0],
					 evt_hdr->len + BT_HCI_EVT_HDR_SIZE);
		cmd_complete_or_status.occurred = false;

		*msg_type_out = SDC_HCI_MSG_TYPE_EVT;

		return 0;
	}

	const int retval = sdc_hci_get(msg_out, (uint8_t *)msg_type_out);

	return retval;
}
