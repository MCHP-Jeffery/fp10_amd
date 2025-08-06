/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __DEV_MPC_H__
#define __DEV_MPC_H__

#include <stdint.h>
#include <stdbool.h>

/* MPC register */
#define DEV_MPC_DATALENGH_REG           0x00
#define DEV_MPC_POSTCODE_COUNT_REG      0x01
#define DEV_MPC_POSTCODE_TYPE_REG       0x03
#define DEV_MPC_POSTCODE_REG            0x04
#define DEV_MPC_TIMESTAMP_REG           0x0C
#define DEV_MPC_BOARDID_REG             0x10
#define DEV_MPC_CLEAR_SEC_REG           0x11
#define DEV_MPC_DIGIT_CTRL_REG          0x12
#define DEV_MPC_PRODUCT_ID_REG          0xFD
#define DEV_MPC_MANUFACTUER_ID_REG      0xFE
#define DEV_MPC_REVISION_REG            0xFF

#define DEV_MPC_DISPLAY_MODE_REG        0x27
#define DEV_MPC_EC_VERSION_REG          0x30
#define DEV_MPC_PD0_VERSION_REG         0x35
#define DEV_MPC_PD1_VERSION_REG         0x38
#define DEV_MPC_MAC_REG                 0x60
#define DEV_MPC_BVER_REG                0x90

typedef struct {
	uint8_t  scanLimit;
	uint8_t  brightnessAll;
	uint8_t  brightnessHalf;
	uint8_t  DPs;
	uint32_t rawLow;
	uint32_t rawHigh;
	uint32_t isstring;
	uint32_t OnOrOff;
} FRAME_BUF_MPC_32BIT;

/* mpc device init */
void dev_mpc_init(uint8_t i2cPort);
/* mpc shows postcode with number */
void dev_mpc_32bit_postcode(uint32_t pc, uint8_t dp, uint8_t limit);
/* mpc shows postcode with chart */
bool dev_mpc_print(const char * format, ...);
/* mpc postcode LED turn on */
void dev_mpc_32bit_turnOn(uint8_t brightness);
/* mpc postcode LED turn off */
void dev_mpc_32bit_turnOff(void);
/* mpc set status */
void dev_mpc_set_sts(bool status);
/* mpc get status */
bool dev_mpc_get_sts(void);
/* mpc reset */
void dev_mpc_32bit_reset(void);
/* mpc set EC version */
void dev_mpc_setEcVersion(uint8_t* ecVer, uint8_t* pd0Ver, uint8_t* pd1Ver);
/* mpc set the bios version */
void dev_mpc_setBiosVersion(uint8_t* biosVer, uint8_t length);
/* mpc set the mac address version */
void dev_mpc_setMacVersion(uint8_t* macVer, uint8_t length);

#endif // end of __DEV_MPC_H__

