/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include "dev_mp2945.h"
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <logging/log.h>
#include "board_config.h"
#include <dev_utility.h>
#include "i2c_hub.h"
LOG_MODULE_REGISTER(mp2945, CONFIG_MP2945_LOG_LEVEL);

#ifndef mp2945Dev
#define mp2945Dev I2C_2
#endif

uint32_t dev_mp2945_regAccess(bool isRead, uint8_t dev, uint8_t slv, uint8_t reg, uint8_t *pByte, uint8_t len)
{
	uint8_t retry = 3;
	uint32_t ret = 0;

	while (retry) {
		retry --;
		ret = 0;
		if (isRead) {
			ret = i2c_hub_burst_read(mp2945Dev, slv, reg, pByte, len);
		} else {
			ret = i2c_hub_burst_write(mp2945Dev, slv, reg, pByte, len);
		}
#if (CONFIG_LOG)
		LOG_CLEARBUF;
		for ( uint32_t i = 0; i < len; i++ ) {
			LOG_APPEND(" %02X", *((uint8_t *)pByte + i));
		}
		LOG_DBG("MP2945@ %02X %s [%02X], ret %d, data(%d)%s", slv, isRead ? "R" : "W", reg, ret, 1, LOG_BUF);
#endif
		if (ret == 0)
			return ret;
	}
	if (!retry) {
		LOG_ERR("[!!Fatal error!!] on MP2945 @ %02X %s [%02X], ret %d", slv, isRead ? "R" : "W", reg, ret);
	}
	return ret;
}

void dev_mp2945_read_bytes(uint8_t address, uint8_t offset, uint8_t *data, uint8_t len)
{
	dev_mp2945_regAccess(1, mp2945Dev, address, offset, data, len);
}

void dev_mp2945_write_bytes(uint8_t address, uint8_t offset, uint8_t *data, uint8_t len)
{
	dev_mp2945_regAccess(0, mp2945Dev, address, offset, data, len);
}

bool dev_mp2945_ready(uint8_t address)
{
	uint8_t inputBuffer[8], outputBuffer[8];
	uint32_t ret;

	inputBuffer[0] = DEV_MP2945_PAGE0;
	ret = dev_mp2945_regAccess(0, mp2945Dev, address, DEV_MP2945_CMD_PAGE, inputBuffer, 1);
	if (ret != 0)
		return false;

	ret = dev_mp2945_regAccess(1, mp2945Dev, address, DEV_MP2945_CMD_MFR_ADDR_PMBUS, outputBuffer, 2);
	if (ret != 0)
		return false;

	if ((outputBuffer[0] != 0xFF) || (outputBuffer[1] != 0xFF))
		return true;
	else
		return false;
}

void dev_mp2945_status(uint8_t address, uint8_t page)
{
	uint8_t inputBuffer[8], outputBuffer[8];
	
	/* Read mp2945 status 0x87 */
	inputBuffer[0] = page;
	dev_mp2945_write_bytes(address, DEV_MP2945_CMD_PAGE, inputBuffer, 1);
	
	dev_mp2945_read_bytes(address, DEV_MP2945_CMD_MFR_CML, outputBuffer, 1);
	
	LOG_DBG("MP2945 Page:%x, Status:%x", page, outputBuffer[0]);
}
