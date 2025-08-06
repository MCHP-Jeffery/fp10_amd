/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <errno.h>
#include <logging/log.h>
#include <drivers/spi.h>
#include "amd_crb_drivers_spiFlash.h"
#include "board_config.h"
#include "system.h"
#ifdef CONFIG_PINCTRL
#include "gpio_ec.h"
#include <drivers/pinctrl.h>
#endif

LOG_MODULE_REGISTER(spiFlash, CONFIG_SPI_FLASH_LOG_LEVEL);

#define SPI_FLASH_RESET_DELAY_US             40U
#define SPI_FLASH_MHZ_TO_HZ(x)               ((x) * 1000000U)
#define SPI_FLASH_MAX_RESPONSE               10U

/* spi device */
static const struct device *spi_dev;
static struct spi_config spi_cfg_single;
static struct spi_config spi_cfg_quad;

#ifdef CONFIG_PINCTRL
/* Device constant configuration parameters */
struct spi_qmspi_config {
	struct qmspi_regs *regs;
	uint32_t cs1_freq;
	uint32_t cs_timing;
	uint16_t taps_adj;
	uint8_t girq;
	uint8_t girq_pos;
	uint8_t girq_nvic_aggr;
	uint8_t girq_nvic_direct;
	uint8_t irq_pri;
	uint8_t pcr_idx;
	uint8_t pcr_pos;
	uint8_t port_sel;
	uint8_t chip_sel;
	uint8_t width;	/* 0(half) 1(single), 2(dual), 4(quad) */
	uint8_t unused[2];
	const struct pinctrl_dev_config *pcfg;
	void (*irq_config_func)(void);
};
#endif

/**
 * @brief SPI logical command needed to map to vendor-specific opcodes
 */
enum amd_crb_drivers_command_index {
	SPIF_RD_STS1_CMD_INDEX,
	SPIF_RD_STS2_CMD_INDEX,
	SPIF_EN_RST_CMD_INDEX,
	SPIF_RST_CMD_INDEX,
	SPIF_RD_JEDEC_ID_INDEX,
	SPIF_RD_DATA_INDEX,
	/* Devices of 32MB/256Mbit must also support a command to enter 4-byte
	 * address mode
	 */
	SPIF_FOUR_BYTE_CMD_INDEX,
	SPIF_WRITE_ENABLE_INDEX,
	SPIF_WRITE_NV_REGISTER_INDEX,
	SPIF_READ_NV_REGISTER_INDEX,
	SPIF_READ_SDF_INDEX,
	SPIF_4_BYTE_ADDR_ENTER_OPCODE,
	SPIF_READ_UNIQUE_ID,
	SPIF_CONTINUOUS_MODE_GET_GD,
	SPIF_CONTINUOUS_MODE_OPCODE_GD,
};


/**
 * @brief Describes a SPI command.
 */
static struct amd_crb_drivers_spi_transaction amd_crb_drivers_qspi_read[] = {
	[SPIF_RD_STS1_CMD_INDEX] = {
		.buf = { SPIF_COMMAND_READ_STATUS_REG1 },
		.tx_len = 1,
		.rx_len = 1,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_RD_STS2_CMD_INDEX] = {
		.buf = { SPIF_COMMAND_READ_STATUS_REG2 },
		.tx_len = 1,
		.rx_len = 2,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_EN_RST_CMD_INDEX] = {
		.buf = { SPIF_COMMAND_ENABLE_RST_OPCODE },
		.tx_len = 1,
		.rx_len = 0,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_RST_CMD_INDEX] = {
		.buf = { SPIF_COMMAND_RESET_OPCODE },
		.tx_len = 1,
		.rx_len = 0,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_RD_JEDEC_ID_INDEX] = {
		.buf = { SPIF_COMMAND_JEDEC_ID },
		.tx_len = 1,
		.rx_len = 2,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_RD_DATA_INDEX] = {
		.buf = { SPIF_COMMAND_FAST_READ, 0x00, 0x00, 0x00 },  /* Read data with 24bits address */
		.tx_len = 4,
		.rx_len = 1,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 8,
	},
	[SPIF_FOUR_BYTE_CMD_INDEX] = {
		.buf = { SPIF_COMMAND_4_BYTE_ADDR_ENTER_OPCODE },
		.tx_len = 1,
		.rx_len = 0,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_WRITE_ENABLE_INDEX] = {
		.buf = { SPIF_COMMAND_WRITE_ENABLE },
		.tx_len = 1,
		.rx_len = 0,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	/* Buffer data smaller than tx_len, so driver transmit dummy clocks */
	[SPIF_READ_NV_REGISTER_INDEX] = {
		.buf = { SPIF_COMMAND_READ_VOLATILE_CFG_OPCODE, 0x00, 0x00, 0x06 },
		.tx_len = 5,
		.rx_len = 1,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_READ_SDF_INDEX] = {
		.buf = { SPIF_COMMAND_READ_SFDP_REG, 0x00, 0x00, 0x00 },
		.tx_len = 4,
		.rx_len = 1,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 8,
	},
	[SPIF_4_BYTE_ADDR_ENTER_OPCODE] = {
		.buf = { SPIF_COMMAND_4_BYTE_ADDR_ENTER_OPCODE, 0x00, 0x00, 0x00 },
		.tx_len = 4,
		.rx_len = 1,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 0,
	},
	[SPIF_READ_UNIQUE_ID] = {
		.buf = { SPIF_COMMAND_READ_UNIQUE_ID, 0x00, 0x00, 0x00 },
		.tx_len = 4,
		.rx_len = 1,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 8,
	},
	[SPIF_CONTINUOUS_MODE_GET_GD] = {
		.buf = { SPIF_COMMAND_CONTINUOUS_MODE_GET_GD, 0x00, 0x00, 0x06 },
		.tx_len = 4,
		.rx_len = 1,
		.mode = SPI_LINES_SINGLE,
		.dummyCycle = 8,
	},
	[SPIF_CONTINUOUS_MODE_OPCODE_GD] = {
	.buf = { SPIF_COMMAND_CONTINUOUS_MODE_OPCODE_GD, 0x00, 0x00, 0x06,0xFE },
	.tx_len = 5,
	.rx_len = 1,
	.mode = SPI_LINES_SINGLE,
	.dummyCycle = 0,
	},

};

/**
 * amd_crb_drivers_spi_transaction
 *
 * @param [in]   command:   SPI command idx
 * @return 0 spi command code
 *
 * @note
 *  return the command code from table
 */
static struct amd_crb_drivers_spi_transaction spi_cmd(enum amd_crb_drivers_command_index command)
{
	return amd_crb_drivers_qspi_read[command];
}

/**
 * amd_crb_drivers_sFlashReady
 *
 * @return 0 if spi flash is ready
 *
 * @note
 *  check if spi flash is ready
 */
bool amd_crb_drivers_sFlashReady(void)
{
	if (spi_dev == NULL)
		return false;
	else
		return true;
}

/**
 * amd_crb_drivers_sFlashInit
 * @return 0 if spi flash is ready
 *
 * @note
 *  spi flash init
 */
int amd_crb_drivers_sFlashInit(void)
{
	spi_dev = device_get_binding(SPI_0);
	if (!spi_dev) {
		LOG_ERR("Failed to bind %s", SPI_0);
		return -ENODEV;
	};

	/* configure spi single mode */
	spi_cfg_single.frequency = SPI_FLASH_MHZ_TO_HZ(8);
	spi_cfg_single.operation = SPI_OP_MODE_MASTER | SPI_TRANSFER_MSB
			    | SPI_WORD_SET(8) | SPI_MODE_CPHA | SPI_MODE_CPOL | SPI_LINES_SINGLE;
	spi_cfg_single.slave = 0;
	spi_cfg_single.cs = NULL;

	/* configure spi quad mode */
	spi_cfg_quad.frequency = SPI_FLASH_MHZ_TO_HZ(8);
	spi_cfg_quad.operation = SPI_OP_MODE_MASTER | SPI_TRANSFER_MSB
				| SPI_WORD_SET(8) | SPI_MODE_CPHA | SPI_MODE_CPOL | SPI_LINES_QUAD;
	spi_cfg_quad.slave = 0;
	spi_cfg_quad.cs = NULL;

	#ifdef CONFIG_PINCTRL
	/* Workaround the SPI CLK would cause system cannot bootup */
	gpio_force_configure_pin(SHD_CS, GPIO_INPUT);
	gpio_force_configure_pin(SHD_CLK, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO0, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO1, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO2, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO3, GPIO_INPUT);
	#endif

	return 0;
}


/**
 * amd_crb_drivers_sFlashSendCmd
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   cmd:           comand code
 * @param [in]   resp:          resp buffer pointer
 * @param [in]   mode:          spi mode
 * @return 0 successful
 *
 * @note
 *  send spi flash command code and get response
 */
int amd_crb_drivers_sFlashSendCmd(uint8_t slave_index, struct amd_crb_drivers_spi_transaction cmd, uint8_t *resp, uint32_t mode)
{
	int ret;
	uint8_t data[SPI_FLASH_MAX_RESPONSE];
	struct spi_buf rx;
	struct spi_buf tx[2];
	struct spi_buf_set rx_bufs = {
		.buffers = NULL,
		.count = 0,
	};

	struct spi_buf_set tx_bufs = {
		.buffers = &tx[0],
		.count = 1,
	};

	#ifdef CONFIG_PINCTRL
	const struct spi_qmspi_config *cfg = spi_dev->config;
	#endif

	#ifdef CONFIG_PINCTRL
	/**
	 * Workaround the SPI CLK would cause system cannot bootup
	 * Set SPI bus to native function before spi_transceive
	 */
	pinctrl_apply_state(cfg->pcfg, PINCTRL_STATE_DEFAULT);
	#endif

	tx[0].buf = cmd.buf;
	tx[0].len = cmd.tx_len;

	if (cmd.dummyCycle) {
		tx_bufs.count = 2;
		tx[1].buf = NULL;
		tx[1].len = cmd.dummyCycle;
	}

	if (resp == NULL)
		rx.buf = data;
	else
		rx.buf = resp;
	rx.len = cmd.rx_len;

	/**Increase SPI driver compatibility, do not indicate RX buffer despite
	 * of the buffers been empty
	 */
	if (cmd.rx_len) {
		rx_bufs.buffers = &rx;
		rx_bufs.count = 1;
	}

	spi_cfg_single.slave = slave_index;

	ret = spi_transceive(spi_dev, &spi_cfg_single, &tx_bufs, &rx_bufs);
	if (ret != 0) {
		LOG_ERR("SPI transceive error: %d", ret);
		return ret;
	}

	#ifdef CONFIG_PINCTRL
	/* Workaround the SPI CLK would cause system cannot bootup */
	gpio_force_configure_pin(SHD_CS, GPIO_INPUT);
	gpio_force_configure_pin(SHD_CLK, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO0, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO1, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO2, GPIO_INPUT);
	gpio_force_configure_pin(SHD_IO3, GPIO_INPUT);
	#endif
	return 0;
}

/**
 * amd_crb_drivers_sFlashRead
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   offset:        flash offset to read
 * @param [in]   size:          data length
 * @param [in]   resp:          response buffer pointer
 * @return 0 successful
 *
 * @note
 *  single read spi flash
 */
int amd_crb_drivers_sFlashRead(uint8_t slave_index, uint32_t offset, uint32_t size, uint8_t *resp)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = { SPIF_RD_DATA_INDEX };

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);

		spi_command.rx_len = size;
		spi_command.buf[1] = (uint8_t)(offset >> 16);
		spi_command.buf[2] = (uint8_t)(offset >> 8);
		spi_command.buf[3] = (uint8_t)offset;

		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);

		if (ret != 0) {
			LOG_ERR("SPI read error: %d", ret);
			return ret;
		}

	}
	return 0;
}

/**
 * amd_crb_drivers_sFlashQspiReadStatus
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   resp:          resp buffer pointer
 * @return 0 successful
 *
 * @note
 *  read spi flash status
 */
int amd_crb_drivers_sFlashQspiReadStatus(uint8_t slave_index, uint8_t *resp)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = {
		SPIF_RD_STS1_CMD_INDEX
	};


	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);
		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);
		if (ret) {
			return ret;
		}
	}
	return 0;
}

/**
 * amd_crb_drivers_sFlashQspiRestDev
 *
 * @param [in]   slave_index:   spi flash number
 * @return 0 successful
 *
 * @note
 *  send command to reset spi flash device
 */
int amd_crb_drivers_sFlashQspiRestDev(uint8_t slave_index)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = { SPIF_EN_RST_CMD_INDEX, SPIF_RST_CMD_INDEX };

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);
		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, NULL,
				SPI_LINES_QUAD);
		if (ret) {
			return ret;
		}
	}

	k_busy_wait(SPI_FLASH_RESET_DELAY_US);
	return ret;
}

/**
 * amd_crb_drivers_sFlashJedecId
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   resp:          resp buffer pointer
 * @return 0 successful
 *
 * @note
 *  read spi flash jedec id
 */
int amd_crb_drivers_sFlashJedecId(uint8_t slave_index, uint8_t *resp)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = { SPIF_RD_JEDEC_ID_INDEX };


	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);
		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);
		if (ret) {
			return ret;
		}

	}

	return 0;
}
/**
 * amd_crb_drivers_flashSfdpTableRead
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   offset:        flash offset to read
 * @param [in]   size:          data length
 * @param [in]   resp:          response buffer pointer
 * @return 0 successful
 *
 * @note
 *  single read spi flash
 */

int amd_crb_drivers_flashSfdpTableRead(uint8_t slave_index, uint32_t offset, uint32_t size, uint8_t *resp)
{
 int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = { SPIF_READ_SDF_INDEX };

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);

		spi_command.rx_len = size;
		spi_command.buf[1] = (uint8_t)(offset >> 16);
		spi_command.buf[2] = (uint8_t)(offset >> 8);
		spi_command.buf[3] = (uint8_t)offset;

		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);

		if (ret != 0) {
			LOG_ERR("SPI read error: %d", ret);
			return ret;
		}

	}
	return 0;
}

/**
 * amd_crb_drivers_sUniqId
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   offset:        flash offset to read
 * @param [in]   size:          data length
 * @param [in]   resp:          response buffer pointer
 * @return 0 successful
 *
 * @note
 *  single read spi flash
 */
int amd_crb_drivers_sUniqId(uint8_t slave_index, uint32_t offset, uint32_t size, uint8_t *resp)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = { SPIF_READ_UNIQUE_ID };

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);

		spi_command.rx_len = size;
		spi_command.buf[1] = (uint8_t)(offset >> 16);
		spi_command.buf[2] = (uint8_t)(offset >> 8);
		spi_command.buf[3] = (uint8_t)offset;

		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);

		if (ret != 0) {
			LOG_ERR("SPI read error: %d", ret);
			return ret;
		}

	}
	return 0;
}

/**
 * amd_crb_drivers_GetContinueMode
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   offset:        flash offset to read
 * @param [in]   size:          data length
 * @param [in]   resp:          response buffer pointer
 * @return 0 successful
 *
 * @note
 *  single read spi flash
 */
int amd_crb_drivers_GetContinueMode(uint8_t slave_index, uint32_t offset, uint32_t size, uint8_t *resp)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = { SPIF_CONTINUOUS_MODE_GET_GD };

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);

		spi_command.rx_len = size;
		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);

		if (ret != 0) {
			LOG_ERR("SPI read error: %d", ret);
			return ret;
		}

	}
	return 0;
}

/**
 * amd_crb_drivers_GetStatus2
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   offset:        flash offset to read
 * @param [in]   size:          data length
 * @param [in]   resp:          response buffer pointer
 * @return 0 successful
 *
 * @note
 *  single read spi flash
 */
int amd_crb_drivers_GetStatus2(uint8_t slave_index, uint32_t offset, uint32_t size, uint8_t *resp)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = { SPIF_RD_STS2_CMD_INDEX };

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);

		spi_command.rx_len = size;
		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);

		if (ret != 0) {
			LOG_ERR("SPI read error: %d", ret);
			return ret;
		}

	}
	return 0;
}

/**
 * amd_crb_drivers_Set ContinueMode
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   offset:        flash offset to read
 * @param [in]   size:          data length
 * @param [in]   resp:          response buffer pointer
 * @return 0 successful
 *
 * @note
 *  single read spi flash
 */
int amd_crb_drivers_SetContinueMode(uint8_t slave_index, uint32_t offset, uint32_t size, uint8_t *resp)
{
	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	

	enum amd_crb_drivers_command_index cmds1[] = { SPIF_WRITE_ENABLE_INDEX, };
	
		for (int i = 0; i < ARRAY_SIZE(cmds1); i++) {
			spi_command = spi_cmd(cmds1[i]);
			ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, NULL,
					SPI_LINES_QUAD);
			if (ret) {
				return ret;
			}
		}
		
	enum amd_crb_drivers_command_index cmds[] = { SPIF_CONTINUOUS_MODE_OPCODE_GD };

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);

		spi_command.rx_len = size;
		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);

		if (ret != 0) {
			LOG_ERR("SPI read error: %d", ret);
			return ret;
		}

	}
	return 0;
}

/**
 * amd_crb_drivers_SetQuaMode
 *
 * @param [in]   slave_index:   spi flash number
 * @param [in]   offset:        flash offset to read
 * @param [in]   size:          data length
 * @param [in]   resp:          response buffer pointer
 * @return 0 successful
 *
 * @note
 *  single read spi flash
 */
int amd_crb_drivers_SetQuaMode(uint8_t slave_index, uint32_t offset, uint32_t size, uint8_t *resp)
{

	int ret;
	struct amd_crb_drivers_spi_transaction spi_command;

	enum amd_crb_drivers_command_index cmds[] = {
		SPIF_FOUR_BYTE_CMD_INDEX
	};

	for (int i = 0; i < ARRAY_SIZE(cmds); i++) {
		spi_command = spi_cmd(cmds[i]);
		ret = amd_crb_drivers_sFlashSendCmd(slave_index, spi_command, resp,
				 SPI_LINES_SINGLE);
		if (ret) {
			return ret;
		}
	}
	return 0;
}

