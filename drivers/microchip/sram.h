/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __SRAM_H__
#define __SRAM_H__

#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <assert.h>
#include <soc.h>

typedef enum {
	MD_SRAM_INS0,
	MD_SRAM_INS1
} MD_SRAM_INSTANCE;

typedef enum {
	MD_SRAM_ACC_DISABLE = 0,
	MD_SRAM_ACC_RO,
	MD_SRAM_ACC_WO,
	MD_SRAM_ACC_RW,
} MD_SRAM_ACC_TYPE;

/*
 * Map range 'ecAddr' to host space {hostAddrHigh, hostAddrLow}
 */
void md_sram_init(MD_SRAM_INSTANCE ins, MD_SRAM_ACC_TYPE accType, uint32_t size, uint32_t hostAddrHigh, uint32_t hostAddrLow, void * ecAddr);

#endif // end of __SRAM_H__
