/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "app_vci.h"
#include "mchp_vci.h"
#include <logging/log.h>
#include "board_config.h"
#include "soc.h"
#ifdef CONFIG_POWER_SOURCE_MANAGEMENT
#include "board_pwrSrc.h"
#endif
LOG_MODULE_REGISTER(vci, CONFIG_SLEEP_LOG_LEVEL);

extern uint8_t g_ui8PwrBtnVciFlag;

/**
 * @brief setup VCI mode
 */
void app_vci(void)
{
	/**
	 * This routine is called at very beginning of FW runs 
	 * that before LOG interface being enabeld. None of UART
	 * logs are permitted here.
	 */
	md_vci_outHigh();

	if (!(md_vci_inputs() & APP_VCI_PWR_BTN_BIT)) {
		g_ui8PwrBtnVciFlag = 1;
	} else {
		g_ui8PwrBtnVciFlag = 0;
	}

	md_vci_inputEnable(APP_VCI_PWR_BTN_BIT + APP_VCI_CHG_ACOK_BIT);
	md_vci_polarity(APP_VCI_CHG_ACOK_BIT);
	if (g_ui8PwrBtnVciFlag && !(md_vci_inputs() & APP_VCI_PWR_BTN_BIT)) {
		g_ui8PwrBtnVciFlag = 1;
	} else {
		g_ui8PwrBtnVciFlag = 0;
	}
}

/**
 * @brief sample power button GPIO to detect if it is triggered during VCI resume
 */
void app_vci_samplePwrBtn()
{
	if (g_ui8PwrBtnVciFlag && !(md_vci_inputs() & APP_VCI_PWR_BTN_BIT)) {
		g_ui8PwrBtnVciFlag = 1;
	} else {
		g_ui8PwrBtnVciFlag = 0;
	}

}

/**
 * @brief enter VCI mode when system in DC S4/5
 */
void app_vci_vtroff()
{
#ifdef CONFIG_POWER_SOURCE_MANAGEMENT
	board_pwrSrc_setACOKReference_vci();
#endif
	LOG_WRN("[VCI]      Turning off EC VTR, goodbye! - ");
	LOG_WRN("[VCI]      Turning off EC VTR, goodbye! - 1");
	LOG_WRN("[VCI]      Turning off EC VTR, goodbye! - 2");
	md_vci_latchReset(APP_VCI_PWR_BTN_BIT);
	md_vci_latchEnable(APP_VCI_PWR_BTN_BIT);
	md_vci_outLow();
}

void app_vci_latchRst(void)
{
	md_vci_latchReset(APP_VCI_PWR_BTN_BIT);
}
