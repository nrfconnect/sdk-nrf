/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#define DT_DRV_COMPAT nordic_nrf_semmc

#include <zephyr/drivers/sdhc.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/sys/util.h>

#include <nrf_semmc.h>
#include <softperipheral_regif.h>
#if defined(CONFIG_SOC_SERIES_NRF54L)
#include <hal/nrf_memconf.h>
#include <hal/nrf_spu.h>
#endif
#include <dmm.h>

LOG_MODULE_REGISTER(sdhc_semmc, CONFIG_SDHC_LOG_LEVEL);

#define VPR_NODE DT_NODELABEL(cpuflpr_vpr)

#define FREQ_DIV_MIN 4
#define FREQ_MIN     KHZ(100)
#define FREQ_MAX     (SP_VPR_BASE_FREQ_HZ / FREQ_DIV_MIN)
#define FREQ_DEFAULT KHZ(400)

struct sdhc_semmc_data {
	struct k_sem finished;
	/* For synchronization of API calls made from different contexts. */
	struct k_sem ctx_lock;
	/* For locking of controller configuration. */
	struct k_sem cfg_lock;
	bool suspended;

	nrf_semmc_config_t semmc_config;
	uint32_t response_buf[NRF_SEMMC_RESPONSE_SIZE];
};

struct sdhc_semmc_config {
	nrf_semmc_t semmc;
	const struct pinctrl_dev_config *pcfg;
	void *mem_reg;
};

static void event_handler(nrf_semmc_event_t const *event, void *context)
{
	const struct device *dev = context;
	struct sdhc_semmc_data *dev_data = dev->data;

	if (event->type == NRF_SEMMC_EVT_XFER_DONE) {
		k_sem_give(&dev_data->finished);
	}
}

static int api_reset(const struct device *dev)
{
	return 0;
}

static int send_request(const struct device *dev,
			nrf_semmc_cmd_desc_t *semmc_cmd,
			nrf_semmc_transfer_desc_t *semmc_transfer,
			int timeout_ms)
{
	struct sdhc_semmc_data *dev_data = dev->data;
	const struct sdhc_semmc_config *dev_config = dev->config;
	k_timeout_t timeout;
	nrf_semmc_error_t err;
	int rc;

	LOG_DBG("CMD%u/%08X", semmc_cmd->cmd, semmc_cmd->arg);

	if (timeout_ms == SDHC_TIMEOUT_FOREVER) {
		timeout = K_FOREVER;
	} else {
		timeout = K_MSEC(timeout_ms);
	}

	k_sem_reset(&dev_data->finished);

	err = nrf_semmc_cmd(&dev_config->semmc, semmc_cmd,
			    &dev_data->semmc_config,
			    semmc_transfer, 1, 0);
	if (err != NRF_SEMMC_SUCCESS) {
		LOG_ERR("nrf_semmc_cmd() failed (%d), CMD%d",
			err, semmc_cmd->cmd);
		return -EIO;
	}

	rc = k_sem_take(&dev_data->finished, timeout);
	if (rc < 0) {
		LOG_ERR("Request for CMD%d timed out",
			semmc_cmd->cmd);

		(void)nrf_semmc_abort(&dev_config->semmc);

		return -ETIMEDOUT;
	}

	if (semmc_cmd->err != NRF_SEMMC_SUCCESS) {
		LOG_ERR("Request for CMD%d failed: %d",
			semmc_cmd->cmd, semmc_cmd->err);
		return -EIO;
	}

	return 0;
}

static int _api_request(const struct device *dev,
			struct sdhc_command *cmd,
			struct sdhc_data *data)
{
	struct sdhc_semmc_data *dev_data = dev->data;
	const struct sdhc_semmc_config *dev_config = dev->config;
	nrf_semmc_cmd_desc_t semmc_cmd = {
		.cmd = (uint8_t)cmd->opcode,
		.arg = cmd->arg,
		.resp_buffer = dev_data->response_buf,
	};
	int rc;

	switch (cmd->response_type & SDHC_NATIVE_RESPONSE_MASK) {
	case SD_RSP_TYPE_NONE:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_NONE;
		break;
	case SD_RSP_TYPE_R1:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R1;
		break;
	case SD_RSP_TYPE_R1b:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R1B;
		break;
	case SD_RSP_TYPE_R2:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R2;
		break;
	case SD_RSP_TYPE_R3:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R3;
		break;
	case SD_RSP_TYPE_R4:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R4;
		break;
	case SD_RSP_TYPE_R5:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R5;
		break;
	case SD_RSP_TYPE_R6:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R6;
		break;
	case SD_RSP_TYPE_R7:
		semmc_cmd.resp_type = NRF_SEMMC_RESP_R7;
		break;
	default:
		LOG_ERR("Unsupported response type: 0x%02X",
			cmd->response_type);
		return -EINVAL;
	}

	if (data == NULL) {
		rc = send_request(dev, &semmc_cmd, NULL, cmd->timeout_ms);
	} else {
		bool write = cmd->opcode == SD_WRITE_SINGLE_BLOCK ||
			     cmd->opcode == SD_WRITE_MULTIPLE_BLOCK;
		nrf_semmc_transfer_desc_t transfer = {
			.block_size = data->block_size,
			.num_blocks = data->blocks,
			.transfer_direction = write ? NRF_SEMMC_WRITE
						    : NRF_SEMMC_READ,
		};
		uint32_t buf_size = data->blocks * data->block_size;

		if (write) {
			rc = dmm_buffer_out_prepare(dev_config->mem_reg,
						    data->data,
						    buf_size,
						    &transfer.buffer);
		} else {
			rc = dmm_buffer_in_prepare(dev_config->mem_reg,
						   data->data,
						   buf_size,
						   &transfer.buffer);
		}
		if (rc < 0) {
			LOG_ERR("Failed to prepare DMM buffer (%d)", rc);
			return rc;
		}

		rc = send_request(dev, &semmc_cmd, &transfer, data->timeout_ms);

		if (write) {
			(void)dmm_buffer_out_release(dev_config->mem_reg,
						     transfer.buffer);
		} else {
			(void)dmm_buffer_in_release(dev_config->mem_reg,
						    data->data,
						    buf_size,
						    transfer.buffer);
		}

		/* According to the SD specification, after a multiple blocks
		 * command (read or write), no matter if successful or not,
		 * the host should issue CMD12 (stop transmission) to force
		 * the card to go back to "tran" state. The SD stack doesn't do
		 * this itself, but expects the host driver to take care of it
		 * (see note in card_read() in sd_ops.c).
		 */
		if (cmd->opcode == SD_READ_MULTIPLE_BLOCK ||
		    cmd->opcode == SD_WRITE_MULTIPLE_BLOCK) {
			nrf_semmc_cmd_desc_t stop_cmd = {
				.cmd = SD_STOP_TRANSMISSION,
				.resp_type = NRF_SEMMC_RESP_R1,
				.resp_buffer = semmc_cmd.resp_buffer,
			};
			int rc2;

			rc2 = send_request(dev, &stop_cmd, NULL, cmd->timeout_ms);
			if (rc2 < 0) {
				return rc2;
			}
		}
	}

	if (rc < 0) {
		return rc;
	}

	if (semmc_cmd.resp_type != NRF_SEMMC_RESP_NONE) {
		BUILD_ASSERT(sizeof(cmd->response) == sizeof(semmc_cmd.response));

		memcpy(cmd->response, semmc_cmd.response, sizeof(cmd->response));
	}

	return 0;
}

static int api_request(const struct device *dev,
		       struct sdhc_command *cmd,
		       struct sdhc_data *data)
{
	struct sdhc_semmc_data *dev_data = dev->data;
	int rc, rc2;

	rc = pm_device_runtime_get(dev);
	if (rc < 0) {
		LOG_ERR("pm_device_runtime_get() failed: %d", rc);
		return rc;
	}

	(void)k_sem_take(&dev_data->ctx_lock, K_FOREVER);

	if (dev_data->suspended) {
		rc = -EFAULT;
	} else {
		int attempts = 1 + cmd->retries;

		do {
			rc = _api_request(dev, cmd, data);
			if (rc >= 0) {
				break;
			}
		} while (--attempts > 0);
	}

	k_sem_give(&dev_data->ctx_lock);

	rc2 = pm_device_runtime_put(dev);
	if (rc2 < 0) {
		LOG_ERR("pm_device_runtime_put() failed: %d", rc2);
		rc = (rc < 0 ? rc : rc2);
	}

	return rc;
}

static int api_set_io(const struct device *dev, struct sdhc_io *ios)
{
	struct sdhc_semmc_data *dev_data = dev->data;
	nrf_semmc_config_t new_config = dev_data->semmc_config;

	if (ios->clock) {
		if (ios->clock < FREQ_MIN ||
		    ios->clock > FREQ_MAX) {
			LOG_ERR("Unsupported frequency: %u", ios->clock);
			return -EINVAL;
		}

		/* The sEMMC soft peripheral uses integer division (discarding
		 * the fractional part) to calculate the frequency divider and
		 * it requires the divider value to be even. Take this into
		 * account when changing the frequency to be used in transfers,
		 * so that the sEMMC can be reconfigured successfully.
		 */
		uint32_t freq_div = DIV_ROUND_UP(SP_VPR_BASE_FREQ_HZ,
						 ios->clock);

		if (freq_div & 1) {
			++freq_div;
		}

		new_config.clk_freq_hz = SP_VPR_BASE_FREQ_HZ / freq_div;

		LOG_DBG("set_io, freq req: %u Hz, act: %u Hz",
			ios->clock, new_config.clk_freq_hz);
	}

	if (ios->bus_width) {
		switch (ios->bus_width) {
		case SDHC_BUS_WIDTH1BIT:
			new_config.bus_width = NRF_SEMMC_BUS_WIDTH_1;
			break;
		case SDHC_BUS_WIDTH4BIT:
			new_config.bus_width = NRF_SEMMC_BUS_WIDTH_4;
			break;
		default:
			LOG_ERR("Unsupported bus width: %d", ios->bus_width);
			return -EINVAL;
		}
	}

	dev_data->semmc_config = new_config;

	return  0;
}

static int api_get_card_present(const struct device *dev)
{
	return  1;
}

static int api_card_busy(const struct device *dev)
{
	const struct sdhc_semmc_config *dev_config = dev->config;

	return nrf_semmc_is_busy(&dev_config->semmc);
}

static int api_get_host_props(const struct device *dev,
			      struct sdhc_host_props *props)
{
	memset(props, 0, sizeof(*props));

	props->f_min = FREQ_MIN;
	props->f_max = FREQ_MAX;

	props->bus_4_bit_support = 1;
	props->host_caps.high_spd_support = 1;
	props->host_caps.vol_330_support = 1;

	return 0;
}

static int dev_pm_action_cb(const struct device *dev,
			    enum pm_device_action action)
{
	struct sdhc_semmc_data *dev_data = dev->data;
	const struct sdhc_semmc_config *dev_config = dev->config;
	int rc;
	nrf_semmc_error_t err;

	if (action == PM_DEVICE_ACTION_RESUME) {
		rc = pinctrl_apply_state(dev_config->pcfg,
					 PINCTRL_STATE_DEFAULT);
		if (rc < 0) {
			LOG_ERR("Cannot apply default pins state (%d)", rc);
			return rc;
		}

		err = nrf_semmc_enable(&dev_config->semmc);
		if (err != NRF_SEMMC_SUCCESS) {
			LOG_ERR("nrf_semmc_enable() failed: %08x", err);
			return -EIO;
		}
#if defined(CONFIG_SOC_SERIES_NRF54L)
		nrf_memconf_ramblock_ret_enable_set(NRF_MEMCONF,
			1, MEMCONF_POWER_RET_MEM0_Pos, false);
#endif

		dev_data->suspended = false;

		return 0;
	}

	if (IS_ENABLED(CONFIG_PM_DEVICE) &&
	    action == PM_DEVICE_ACTION_SUSPEND) {
		if (k_sem_take(&dev_data->ctx_lock, K_NO_WAIT) != 0) {
			LOG_ERR("Controller in use, cannot be suspended");
			return -EBUSY;
		}

		rc = pinctrl_apply_state(dev_config->pcfg,
					 PINCTRL_STATE_SLEEP);
		if (rc < 0) {
			LOG_ERR("Cannot apply sleep pins state (%d)", rc);
			k_sem_give(&dev_data->ctx_lock);
			return rc;
		}

#if defined(CONFIG_SOC_SERIES_NRF54L)
		nrf_memconf_ramblock_ret_enable_set(NRF_MEMCONF,
			1, MEMCONF_POWER_RET_MEM0_Pos, true);
#endif
		err = nrf_semmc_disable(&dev_config->semmc);
		if (err == NRF_SEMMC_SUCCESS) {
			dev_data->suspended = true;
		} else {
			LOG_ERR("nrf_semmc_disable() failed: %08x", err);
		}

		k_sem_give(&dev_data->ctx_lock);

		return err == NRF_SEMMC_SUCCESS ? 0 : -EIO;
	}

	return -ENOTSUP;
}

static int dev_init(const struct device *dev)
{
	struct sdhc_semmc_data *dev_data = dev->data;
	const struct sdhc_semmc_config *dev_config = dev->config;
	int rc;
	nrf_semmc_error_t err;

	dev_data->semmc_config.clk_freq_hz = FREQ_DEFAULT;
	dev_data->semmc_config.bus_width = NRF_SEMMC_BUS_WIDTH_1;

	k_sem_init(&dev_data->finished, 0, 1);
	k_sem_init(&dev_data->ctx_lock, 1, 1);
	k_sem_init(&dev_data->cfg_lock, 1, 1);

#if defined(CONFIG_SOC_SERIES_NRF54L)
#if !defined(CONFIG_TRUSTED_EXECUTION_NONSECURE)
	nrf_spu_periph_perm_secattr_set(NRF_SPU00,
		nrf_address_slave_get(DT_REG_ADDR(DT_NODELABEL(cpuflpr_vpr))),
		true);
#endif
#endif /* defined(CONFIG_SOC_SERIES_NRF54L) */

	IRQ_CONNECT(DT_IRQN(VPR_NODE), DT_IRQ(VPR_NODE, priority),
		    nrfx_isr, nrf_semmc_irq_handler, 0);

	err = nrf_semmc_init(&dev_config->semmc, event_handler, (void *)dev);
	if (err != NRF_SEMMC_SUCCESS) {
		LOG_ERR("nrf_semmc_init() failed: %08x", err);
		return -EIO;
	}

	if (IS_ENABLED(CONFIG_PM_DEVICE_RUNTIME)) {
		rc = pinctrl_apply_state(dev_config->pcfg, PINCTRL_STATE_SLEEP);
		if (rc < 0) {
			LOG_ERR("Cannot apply sleep pins state (%d)", rc);
			return rc;
		}
	}

	return pm_device_driver_init(dev, dev_pm_action_cb);
}

static DEVICE_API(sdhc, drv_api) = {
	.reset = api_reset,
	.request = api_request,
	.set_io = api_set_io,
	.get_card_present = api_get_card_present,
	.card_busy = api_card_busy,
	.get_host_props = api_get_host_props,
};

#define SDHC_SEMMC_INST(inst)						\
	PM_DEVICE_DT_INST_DEFINE(inst, dev_pm_action_cb);		\
	PINCTRL_DT_DEFINE(VPR_NODE);					\
	static struct sdhc_semmc_data dev##inst##_data;			\
	static const struct sdhc_semmc_config dev##inst##_config = {	\
		.semmc = {						\
			.p_reg = (void *)DT_INST_REG_ADDR(inst),	\
			.drv_inst_idx = 0,				\
		},							\
		.pcfg = PINCTRL_DT_DEV_CONFIG_GET(VPR_NODE),		\
		.mem_reg = DMM_DEV_TO_REG(DT_DRV_INST(inst)),		\
	};								\
	DEVICE_DT_INST_DEFINE(inst,					\
		dev_init, PM_DEVICE_DT_INST_GET(inst),			\
		&dev##inst##_data, &dev##inst##_config,			\
		POST_KERNEL, CONFIG_SDHC_INIT_PRIORITY,			\
		&drv_api);

SDHC_SEMMC_INST(0);
