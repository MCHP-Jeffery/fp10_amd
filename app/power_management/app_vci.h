/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __APP_VCI_H__
#define __APP_VCI_H__

#include <stdint.h>
#include <stdbool.h>
#include "dev_utility.h"

#define APP_VCI_IN0            cbit(0)  // nVIC_IN[0] - GND
#define APP_VCI_CHG_ACOK_BIT   cbit(1)	// nVIC_IN[1] - CHG_ACOK, high active
#define APP_VCI_PWR_BTN_BIT    cbit(2)	// nVIC_IN[2] - PWRBTN, low active
#define APP_VCI_IN3            cbit(3)	// nVIC_IN[3] - TP8/NC; was USBC_I2C_INT#, low active

/**
 * @brief Enable vci function. must call it early.
 */
void app_vci( void );

/**
 * @brief Sample whether wake by power button to determine powerseq. must call it early.
 */
void app_vci_samplePwrBtn( void );

/**
 * @brief exit vci firmware control to enter vci sleep.
 */
void app_vci_vtroff( void );

void app_vci_latchRst(void);
#endif

