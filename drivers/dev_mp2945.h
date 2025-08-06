/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __DEV_MP2945_H__
#define __DEV_MP2945_H__

#include <stdint.h>
#include <stdbool.h>

#define DEV_MP2945_CMD_PAGE               (0x00)
#define DEV_MP2945_CMD_OPERATION          (0x01)
#define DEV_MP2945_CMD_CLEAR_FAULTS       (0x03)
#define DEV_MP2945_CMD_STORE_USER_ALL     (0x15)
#define DEV_MP2945_CMD_RESTORE_USER_ALL   (0x16)
#define DEV_MP2945_CMD_MFR_CML            (0x87)
#define DEV_MP2945_CMD_MFR_ADDR_PMBUS     (0xED)
#define DEV_MP2945_CMD_PRODUCT_ID         (0xF0)

typedef enum {
	DEV_MP2945_PAGE0 = 0,
	DEV_MP2945_PAGE1,
	DEV_MP2945_PAGE2
} DEV_MP2945_PAGE;

/**
 * @brief Get mp2945 ready status.
 *
 * @return ready status.
 */
bool dev_mp2945_ready(uint8_t address);

/**
 * @brief Read mp2945 status 0x87.
 *
 * @param address mp2945 i2c address.
 * @param page page.
 */
void dev_mp2945_status(uint8_t address, uint8_t page);

/**
 * @brief Read data from mp2945.
 *
 * @param address i2c address.
 * @param offset data offset.
 * @param data data pointer.
 * @param len length of the data.
 */
void dev_mp2945_read_bytes(uint8_t address, uint8_t offset, uint8_t *data, uint8_t len);

/**
 * @brief Write data to mp2845.
 *
 * @param address i2c address.
 * @param offset data offset.
 * @param data data pointer.
 * @param len length of the data.
 */
void dev_mp2945_write_bytes(uint8_t address, uint8_t offset, uint8_t *data, uint8_t len);

#endif // end of __DEV_MP2945_H__

