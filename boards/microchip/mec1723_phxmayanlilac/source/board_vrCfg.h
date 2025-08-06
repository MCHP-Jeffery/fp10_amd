/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __BOARD_VRCFG_H__
#define __BOARD_VRCFG_H__

#include <stdint.h>
#include <stdbool.h>

#include "dev_mp2845_SVI3.h"

/* special vr config version for debug and it will trigger upgarde every time power on */
#define VR_CFG_DEBUG_VERSION    (0x4583)

/* vr table */
extern DEV_SVI3_CPMPRESSED g_svi3VrCfg[];
/* vr table select based on boar id */
uint32_t board_vrCfg_brdId2TabId(void);
/* vr table get register setting */
uint16_t board_vrCfg_getRegSetting(uint32_t tabId, uint8_t pageId, uint8_t reg);
/* vr table get table version */
uint16_t board_vrCfg_getTabVersion(uint32_t tabId);
/* vr table exit low power mode */
void board_vrCfg_exitLowPwrMode(void);
/* single vr table init */
void board_vrCfg_porInit(uint8_t slvAddr);
/* setup the vr module VDD core power rail */
void board_vrCfg_setupVddCore(void);
/* vr table init called in the power sequence (vr module is available after S5 power rail ready) */
void board_vrCfg_vr_init(void);
#endif // end of __BOARD_VRCFG_H__
