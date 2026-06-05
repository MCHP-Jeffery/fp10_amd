/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __MCHP_VCI_H__
#define __MCHP_VCI_H__

#include <stdint.h>
#include <stdbool.h>
#include "dev_utility.h"

#ifdef CONFIG_VCI
/**
 * @brief Enter firmware control mode and vci_out is high.
 */
void md_vci_outHigh( void );

/**
 * @brief Exit firmware control mode and vci_out is low.
 */
void md_vci_outLow( void );

/**
 * @brief Enable vci input, BIT[6:0] represent VCI_IN[6:0].
 */
void md_vci_inputEnable(uint8_t u8ie);

void md_vci_latchReset(uint8_t u8ie);
void md_vci_latchEnable(uint8_t u8ie);

/**
 * @brief Flip vci input, BIT[6:0] represent VCI_IN[6:0].
 * 
 * VCI by default low active
 * Flip polarity for high active pins
 */
void md_vci_polarity(uint8_t u8pol);

/*
 *@brief  VCI by default low active
 * Flip polarity for low active pins
 */
void md_vci_polarity_reset(uint8_t u8pol);

/**
 * @brief Get VCI input status.
 * 
 * @retval Input status, BIT[6:0] represent VCI_IN[6:0].
 */
uint8_t md_vci_inputs( void );
#endif

/**
 * @brief VCI_IN default alt func is vci, set it to gpio.
 */
void md_vci_set_alt_func_to_gpio(void);

/**
 * @brief Disable battery-powered gpio so they can be used as regular gpios.
 *
 */
void bgpo_disable(void);

/**
 * @brief Enable battery-powered gpio so they can be used as regular gpios.
 *
 */
void bgpo_enable(uint8_t bgpoNum);

/**
 * @brief Set battery-powered gpio output to high or low
 *
 */
void bgpo_output(uint8_t bgpoNum, bool status);
#endif // end of __MCHP_VCI_H__
