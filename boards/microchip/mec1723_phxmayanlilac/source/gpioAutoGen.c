/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <zephyr.h>
#include <device.h>
#include <errno.h>
#ifdef CONFIG_PINCTRL
#include <drivers/pinctrl.h>
#else
#include <drivers/pinmux.h>
#endif
#include "system.h"
#include "app_pseq.h"
#include <logging/log.h>
#include "gpio_ec.h"
#include "common_mec172x.h"
#include "board_config.h"
#include "app_acpi.h"

/***********************************************************************
 *                                                                     *
 * Runtime GPIO settings                                               *
 *                                                                     *
 ***********************************************************************/

struct gpio_ec_config AMDMEC1701_cfg_s_rtG3[] =  {
	GPIO_RUNTIME_SWITCH_G3
};


struct gpio_ec_config AMDMEC1701_cfg_s_rtS5S4[] =  {
	GPIO_RUNTIME_SWITCH_S5S4
};

struct gpio_ec_config AMDMEC1701_cfg_s_rtS3[] =  {
	GPIO_RUNTIME_SWITCH_S3
};	

struct gpio_ec_config AMDMEC1701_cfg_s_rtS0[] =  {
	GPIO_RUNTIME_SWITCH_S0
};	

void __autoGen_runtimeGpioSwitching (enum system_power_state pwr_state ) {
	switch (pwr_state) {
		case SYSTEM_G3_STATE:
			gpio_configure_array(AMDMEC1701_cfg_s_rtG3, ARRAY_SIZE(AMDMEC1701_cfg_s_rtG3));
			break;
		case SYSTEM_S4_STATE:
		case SYSTEM_S5_STATE:
			gpio_configure_array(AMDMEC1701_cfg_s_rtS5S4, ARRAY_SIZE(AMDMEC1701_cfg_s_rtS5S4));
			break;
		case SYSTEM_S3_STATE:
			gpio_configure_array(AMDMEC1701_cfg_s_rtS3, ARRAY_SIZE(AMDMEC1701_cfg_s_rtS3));
			break;
		case SYSTEM_S0_STATE:
			gpio_configure_array(AMDMEC1701_cfg_s_rtS0, ARRAY_SIZE(AMDMEC1701_cfg_s_rtS0));
			break;
		default:
			break;
	}
}

/***********************************************************************
 *                                                                     *
 * EC ACPI Space                                                       *
 *                                                                     *
 ***********************************************************************/
void __autogen_AcpiHandler_GIO0 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 3) return;

    if (isRead) {
        retVal |= gpio_read_pin( AC_PWR_PRNST_N ) ? 0x01 : 0x00;	// GPIO175/KSO17
        retVal |= gpio_read_pin( EVAL_PWRGD )       ? 0x02 : 0x00;	// GPIO244
        retVal |= gpio_read_pin( UART_DBG_PRNST_N ) ? 0x04 : 0x00;	// GPIO203/ADC03
        retVal |= gpio_read_pin( SD_RESET_N )      ? 0x08 : 0x00;	// GPIO033/RC_ID0
        retVal |= gpio_read_pin( APU_ALERT_N )       ? 0x40 : 0x00;	// GPIO036/RC_ID2/SPI0_MISO
        retVal |= gpio_read_pin( ALW_SYS_PWRGD )    ? 0x80 : 0x00;	// GPIO046/BCM1_DAT/KSO02

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( AC_PWR_PRNST_N ,(retVal & 0x01) ? 1 : 0 );	// GPIO175/KSO17
        gpio_write_pin( EVAL_PWRGD ,      (retVal & 0x02) ? 1 : 0 );	// GPIO244
        gpio_write_pin( UART_DBG_PRNST_N ,(retVal & 0x04) ? 1 : 0 );	// GPIO203/ADC03
        gpio_write_pin( SD_RESET_N ,     (retVal & 0x08) ? 1 : 0 );	// GPIO033/RC_ID0
        gpio_write_pin( APU_ALERT_N ,      (retVal & 0x40) ? 1 : 0 );	// GPIO036/RC_ID2/SPI0_MISO
        gpio_write_pin( ALW_SYS_PWRGD ,   (retVal & 0x80) ? 1 : 0 );	// GPIO046/BCM1_DAT/KSO02
    }
}

void __autogen_AcpiHandler_GIO1 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 4) return;

    if (isRead) {
        retVal |= gpio_read_pin( DDR5_SODIMM_PWR_EN ) ? 0x01 : 0x00;	// GPIO205/ADC05
        retVal |= gpio_read_pin( EVAL_PWREN )  ? 0x02 : 0x00;	// GPIO057/VCC_PWRGD

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( DDR5_SODIMM_PWR_EN ,(retVal & 0x01) ? 1 : 0 );	// GPIO205/ADC05
        gpio_write_pin( EVAL_PWREN , (retVal & 0x02) ? 1 : 0 );	// GPIO057/VCC_PWRGD
    }
}

void __autogen_AcpiHandler_GIO2 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 5) return;

    if (isRead) {
        retVal |= gpio_read_pin( EC_PWRBRK_N )     ? 0x01 : 0x00;	// GPIO243
        retVal |= gpio_read_pin( X1_SLOT_RST_N ) ? 0x02 : 0x00;	// GPIO246
        retVal |= gpio_read_pin( EVAL_19V_EN )      ? 0x04 : 0x00;	// GPIO204/ADC04
        retVal |= gpio_read_pin( EC_AC_PD_N )        ? 0x08 : 0x00;	// GPIO245
        retVal |= gpio_read_pin( PD_SOURCE_ON_N )    ? 0x10 : 0x00;	// GPIO121/PVT_IO0/KSO08
        retVal |= gpio_read_pin( EVAL_SLOT_PWR )  ? 0x20 : 0x00;	// GPIO106/PWROK
        retVal |= gpio_read_pin( EC_BOMAKO_EN )        ? 0x40 : 0x00;	// GPIO043/SB-TSI_CLK
        retVal |= gpio_read_pin( CHG_PROCHOT_N )     ? 0x80 : 0x00;	// GPIO207/ADC07

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( EC_PWRBRK_N ,    (retVal & 0x01) ? 1 : 0 );	// GPIO243
        gpio_write_pin( X1_SLOT_RST_N ,(retVal & 0x02) ? 1 : 0 );	// GPIO246
        gpio_write_pin( EVAL_19V_EN ,     (retVal & 0x04) ? 1 : 0 );	// GPIO204/ADC04
        gpio_write_pin( EC_AC_PD_N ,       (retVal & 0x08) ? 1 : 0 );	// GPIO245
        gpio_write_pin( PD_SOURCE_ON_N ,   (retVal & 0x10) ? 1 : 0 );	// GPIO121/PVT_IO0/KSO08
        gpio_write_pin( EVAL_SLOT_PWR , (retVal & 0x20) ? 1 : 0 );	// GPIO106/PWROK
        gpio_write_pin( EC_BOMAKO_EN ,       (retVal & 0x40) ? 1 : 0 );	// GPIO043/SB-TSI_CLK
        gpio_write_pin( CHG_PROCHOT_N ,    (retVal & 0x80) ? 1 : 0 );	// GPIO207/ADC07
    }
}

void __autogen_AcpiHandler_GIO3 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint8_t retVal = 0;
    if (ui8Idx != ACPI_GPIO_BASE + 6) return;

    if (isRead) {
        retVal |= gpio_read_pin( EVAL_RESET_N )    ? 0x01 : 0x00;	// GPIO126/PVT_IO3/KSO13
        retVal |= gpio_read_pin( LOM_RESET_N )     ? 0x02 : 0x00;	// GPIO127/A20M/UART0_CTS#
        retVal |= gpio_read_pin( DT_RESET_N )      ? 0x04 : 0x00;	// GPIO156/LED0
        retVal |= gpio_read_pin( DDR5_PWR_EN )      ? 0x10 : 0x00;	// GPIO124/GPTP-OUT6/PVT_CS#/KSO11
        retVal |= gpio_read_pin( WLAN_RESET_N )    ? 0x20 : 0x00;	// GPIO051/FAN_TACH1/GTACH1

        if (pui8Data) *pui8Data = retVal;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        gpio_write_pin( EVAL_RESET_N ,   (retVal & 0x01) ? 1 : 0 );	// GPIO126/PVT_IO3/KSO13
        gpio_write_pin( LOM_RESET_N ,    (retVal & 0x02) ? 1 : 0 );	// GPIO127/A20M/UART0_CTS#
        gpio_write_pin( DT_RESET_N ,     (retVal & 0x04) ? 1 : 0 );	// GPIO156/LED0
        gpio_write_pin( DDR5_PWR_EN ,     (retVal & 0x10) ? 1 : 0 );	// GPIO124/GPTP-OUT6/PVT_CS#/KSO11
        gpio_write_pin( WLAN_RESET_N ,   (retVal & 0x20) ? 1 : 0 );	// GPIO051/FAN_TACH1/GTACH1
    }
}

void __autogen_AcpiHandler_GIO4 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{

}

void Board_Gpio_AcpiHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
	switch (ui8Idx)
	{
		case ACPI_GPIO_BASE:

			break;
		case ACPI_GPIO_BASE+1:

			break;
		case ACPI_GPIO_BASE+2:

			break;
		case ACPI_GPIO_BASE+3:
			__autogen_AcpiHandler_GIO0(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+4:
			__autogen_AcpiHandler_GIO1(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+5:
			__autogen_AcpiHandler_GIO2(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+6:
			__autogen_AcpiHandler_GIO3(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+7:
			__autogen_AcpiHandler_GIO4(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+8:
			board_ioexp_AcpiHandler_IOExp10(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+9:
			board_ioexp_AcpiHandler_IOExp11(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+10:
			board_ioexp_AcpiHandler_IOExp0(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+11:
			board_ioexp_AcpiHandler_IOExp1(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+12:
			board_ioexp_AcpiHandler_IOExp2(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+13:
			board_ioexp_AcpiHandler_IOExp3(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+14:
			board_ioexp_AcpiHandler_IOExp4(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+15:
			board_ioexp_AcpiHandler_IOExp5(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+16:
			board_ioexp_AcpiHandler_IOExp6(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+17:
			board_ioexp_AcpiHandler_IOExp7(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+18:
			board_ioexp_AcpiHandler_IOExp8(isRead,ui8Idx,pui8Data);
			break;
		case ACPI_GPIO_BASE+19:
			board_ioexp_AcpiHandler_IOExp9(isRead,ui8Idx,pui8Data);
			break;
		}

}