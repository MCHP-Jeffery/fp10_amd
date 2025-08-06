/*****************************************************************************
 *
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <soc.h>
#include <drivers/gpio.h>
#include "i2c_hub.h"
#include <logging/log.h>
#include "gpio_ec.h"
#include "espi_hub.h"
#include "board_id.h"
#include "board_config.h"
#include "board_sys_config.h"
#include "f_nv_options.h"
#include "f_romSig.h"
#include "stxhmaple_mec1723.h"
#include "amd_crb_drivers_spiFlash.h"
#include "acpiplanes.h"
#include "app_acpi.h"
#include "app_manOs.h"
#include "postcode_led_hub.h"
#include "soc.h"
#include "mchp_vci.h"
#include "mchp_uart.h"

LOG_MODULE_DECLARE(board, CONFIG_BOARD_LOG_LEVEL);

#define VDD_MEM_ADDR                       (0x30)        // For Phoenix/Phoenix2 FP7/FP7r2
#define GPIO_PIN_NULL                      (2ul << 14)   // [15:14]

/* wwan and wlan D3 cold flag */
extern uint8_t g_auxD3Cold;

static uintptr_t soc_ecs_regbase = DT_REG_ADDR(DT_NODELABEL(ecs));

uint32_t _s_autogen_PorInitTable[] = {
    POR_INIT_ACPI,
    POR_INIT_BAT_CHG,
    POR_INIT_DBG,
    POR_INIT_GPIO,
    POR_INIT_JTAG,
    POR_INIT_Keyboard,
    POR_INIT_PWRSEQ,
    POR_INIT_SYS_BUS,
    POR_INIT_THERMAL,

    GPIO_PIN_NULL
};

uint32_t _s_Gpio_IdxOfUseWasSet[] = {
	EVAL_PWRBRK_N,
	EVAL_19V_EN,
	EVAL_SLOT_PWR,
	EVAL_PWREN,

	EVAL_RESET_N,
	LOM_RESET_N,
	SD_RESET_N,
	WLAN_RESET_N,
	WWAN_RESET_N,
	DT_RESET_N,
    
	GPIO_PIN_NULL
};

void board_uart_disable(void)
{
	md_uart_disable(UART0);
}

void board_uart_enable(void)
{
	md_uart_enable(UART0, MD_UART_EM_BAUDRATE__115200, MD_UART_EM_BAUDRATE__8, MD_UART_EM_STOPBITS__1, false);
}

int board_init(void)
{
	int ret;

#if CONFIG_LOG
	//board_uart_enable();
#else
	//board_uart_disable();
#endif

	/**
	 * Get Sys Config from rom 
	 */
	ret = brdSysConfig_Init();
	if (ret) {
		LOG_ERR("Failed to get Sys Config from rom: %d", ret);
		return ret;
	}

	/**
	 * Get binding with GPIO driver
	 */
	ret = gpio_init();
	if (ret) {
		LOG_ERR("Failed to initialize gpio devs: %d", ret);
		return ret;
	}

	/**
	 * Initialize EC GPIO
	 */
	ret = __autoGen_initECGPIO();
	if (ret) {
		LOG_ERR("%s: %d", __func__, ret);
	}

	/* set vci_in to gpio mode to change pin status */
	md_vci_set_alt_func_to_gpio();

	/**
	 * Initialize I2C BUS
	 */
	ret = i2c_hub_config(I2C_7);
	if (ret) {
		return ret;
	}

	ret = i2c_hub_config(I2C_2);
	if (ret) {
		return ret;
	}

	ret = i2c_hub_config(I2C_10);
	if (ret) {
		return ret;
	}

	ret = i2c_hub_config(I2C_0);
	if (ret) {
		return ret;
	}

	/**
	 * Initialize SPI Flash
	 */
	ret = amd_crb_drivers_sFlashInit();
	if (ret) {
		return ret;
	}

	/**
	 * Detect boot mode
	 */
	detect_boot_mode();

	/**
	 * Initialize the platform
	 */
	board_init_platformInit();

	// k_msleep(100);

	return 0;
}

int board_suspend(void)
{

	return 0;
}

int board_resume(void)
{

	return 0;
}

/**
 * This is run from APU_PWROK_SVID ISR context
 */
void board_onApuPwrOK(void)
{
	uint32_t pinList[] = {
		PIN_LIST_DRIVER_TO_HIGH_AFTER_APU_PWROK,
	};
	uint32_t eSPIPins[] = {
		PIN_LIST_ESPI_SIGNALES_TO_PWRON,
	};

	/* power on and set the APU_PWRON + ESPI pins */
	for (uint8_t i = 0; !GPIO_isNullPin(pinList[i]); i++) {
		gpio_write_pin(pinList[i], 1);
		gpio_set_power(pinList[i], MCHP_GPIO_CTRL_PWRG_VTR_IO);
	}

	for (uint8_t i = 0; !GPIO_isNullPin(eSPIPins[i]); i++) {
		gpio_set_power(eSPIPins[i], MCHP_GPIO_CTRL_PWRG_VTR_IO);
	}

	/* set the WWAN and WLAN based on the NV option */
    if (g_auxD3Cold & 0x20) {
        gpio_write_pin(WWAN_RESET_N, 0);
        LOG_DBG("WWAN: %d", gpio_read_pin( WWAN_RESET_N ));
    }
	if (g_auxD3Cold & 0x40) {
		gpio_write_pin(WLAN_RESET_N, 0);
		LOG_DBG("WLAN: %d", gpio_read_pin( WLAN_RESET_N ));
	}
	if (g_auxD3Cold & 0x80) { 
		gpio_write_pin( LOM_RESET_N , 0);
		LOG_DBG("LOM: %d", gpio_read_pin( LOM_RESET_N ));
	}
	if (g_auxD3Cold & 0x01) { 
		gpio_write_pin( SD_RESET_N , 0);
		LOG_DBG("SD: %d", gpio_read_pin( SD_RESET_N ));
	}
}

/**
* PLAT-84470
* Init all of the pin status to 0 on APU_RST# but keep them untouched across S3/S0i3
*/
void board_evalCardCtrlPins(void)
{
	uint32_t pinList[] = {
		PIN_LIST_DRIVER_TO_LOW_BEFORE_EC_SLP_S3_L_TO_HIGH,
	};

	for (uint8_t i = 0; !GPIO_isNullPin(pinList[i]); i++) {
		gpio_write_pin(pinList[i], 0);
		gpio_set_power(pinList[i], MCHP_GPIO_CTRL_PWRG_VTR_IO);
	}
}

/**
 * @brief turn off the jtag interface in case of current leakage
 *
 * @param void
 * @retval void
 */
void board_turnOffJtagInterface (void)
{
	uint32_t jtagPins[] = { POR_INIT_JTAG };
	struct ecs_regs *regs = (struct ecs_regs *)soc_ecs_regbase;

	/* turn off JTAG pins */
	for (uint8_t i = 0; i < sizeof(jtagPins) / sizeof(uint32_t); i++) {
		gpio_set_power(jtagPins[i], MCHP_GPIO_CTRL_PWRG_OFF);
	}

	/* turn off JTAG interface */
	regs->DEBUG_CTRL = 1;
	regs->ETM_CTRL = 0;
}





