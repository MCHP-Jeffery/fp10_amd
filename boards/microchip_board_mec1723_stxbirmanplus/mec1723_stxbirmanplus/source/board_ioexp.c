/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include "board_ioexp.h"
#include "board_id.h"
#include "dev_utility.h"
#include "f_nv_options.h"
#include "dev_pca9535.h"
#include "board_config.h"
#include "board_smtbty.h"

/**************************** *
 *     global valuable        *
 * ************************** */
uint8_t g_S5AlwEnFlag = 0;

/**
 * @brief Init the IOEXP when it is powered on. (power rail in ALW_3V3)
 *        Need to call in the power sequence after S5 power rail ready
 */
void board_ioexp_initIoExp()
{
    /*
     * U140, Slv_0x25, I2C_2
     *
     *        NetName                    BufType  POR_Def  Comment
     * IO_00  WL_RADIO_DISABLE           O        0        To disable WLAN's raido, high active
     * IO_01  BAT_LED#                   OD       1        Battery LED
     * IO_02  BT_RADIO_DISABLE           O        0        To disable Bluetooth radio, high active
     * IO_03  KBC_LOW_BAT#               O        1        To notify APU, to enter low battary mode, low active
     * IO_04  M2_BT_WAKE                 O        0        EC to wake Blue Tooth module. HIGH active
     * IO_05  GNSS_RADIO_DISABLE#        OD       1        To disable WWAN's GNSS raido, low active
     * IO_06  MAIN_RADIO_DISABLE#        OD       1        To disable WWAN's radio, low active
     * IO_07  WWAN_CARD_POWER_OFF#       O        0        To control WWAN power on/off
     * IO_08  DEPOP_MUTE#                O        0        To mute codec POP noise
     * IO_09  NC                         I        x
     * IO_10  PWRGRP_WALLE#_MP2_SEL      O        0        To control SPDT switch, low--WALLE, devices, high--APU MP2
     * IO_11  EVAL_EC_SMBUS1#_SW         OD       1        To switch between EC and APU SMBus1, LOW= SMBUS1, HIGH= EC
     * IO_12  PROCHOT#_BPMODE_EN         O        1        PROCHOT# bypass mode enable
     * IO_13  ADAPTER_OFF                O        0        To gate adapter power source, high active
     * IO_14  AC_SINK_OFF                O        0        To gate AC adapter power source, high active
     * IO_15  PD_SINK_OFF                O        0        To gate PD adapter power source, high active
     */
    dev_pca9535_init( IOEXP_I2C_ADDR_U140_I2C2_0x25,
	                  IOEXP_I2C_PORT_U140_I2C2_0x25,
	                  IOEXP_MASK_O___U140_I2C2_0x25,
	                  IOEXP_MASK_OD__U140_I2C2_0x25,
	                  IOEXP_MASK_POR_U140_I2C2_0x25 );

    /*
     * U141, Slv_0x21, I2C_2
     *
     *        NetName                    BufType  POR_Def  Comment
     * IO_00  TPM_S0I3#                  OD       1        EC to drive this signal low in S0i3 state
     * IO_01  TPM_PWR_EN                 OD       0        EC to enable TPM power, high active
     * IO_02  M2_SSD1_PWREN              OD       0        EC to enable M.2 SSD0 power, high active
     * IO_03  DP0_HPD                    OD       1        EC to drive this signal High/Low to mimic Plug-in/ Plug-out
     * IO_04  DP1_HPD                    OD       1        EC to drive this signal High/Low to mimic Plug-in/ Plug-out
     * IO_05  WWAN_MODULE_RST#           OD       0        To reset WWAN module, high active
     * IO_06  CAM1_PWR_EN_EC             O        0        Camera1 power control
     * IO_07  CAM0_PWR_EN_EC             O        0        Camera0 power control
     * IO_08  SMBUS0_BUFF_EN             OD       1        EC to enable SMBus0 buffer, high active
     * IO_09  SMBUS1_BUFF_EN             OD       1        EC to enable SMBus1 buffer, high active
     * IO_10  MUX0_S1                    O        0        To control 4:1 I2C MUX0 routing, combine with MUX0_S0
     * IO_11  MUX0_S0                    O        0        To control 4:1 I2C MUX0 routing, combine with MUX0_S1
     * IO_12  MUX1_S1                    O        0        To control 4:1 I2C MUX1 routing, combine with MUX1_S0
     * IO_13  MUX1_S0                    O        1        To control 4:1 I2C MUX1 routing, combine with MUX1_S1
     * IO_14  MUX2_S1                    O        0        To control 4:1 I2C MUX2 routing, combine with MUX2_S0
     * IO_15  MUX2_S0                    O        0        To control 4:1 I2C MUX2 routing, combine with MUX2_S1
     */
    dev_pca9535_init( IOEXP_I2C_ADDR_U141_I2C2_0x21,
	                  IOEXP_I2C_PORT_U141_I2C2_0x21,
	                  IOEXP_MASK_O___U141_I2C2_0x21,
	                  IOEXP_MASK_OD__U141_I2C2_0x21,
	                  IOEXP_MASK_POR_U141_I2C2_0x21 );

    /*
     * U148, Slv_0x22, I2C_2
     *
     *        NetName                    BufType  POR_Def  Comment
     * IO_00  TPAD_DISABLE#              OD       1        To disable touch pad, low active
     * IO_01  FPR_LOCK#                  O        1        When active, Finger print enters low power state, should be High for normal operation
     * IO_02  FPR_OFF#                   O        1        High to enable wake up function, low to disable wake up function
     * IO_03  FPR_PWREN                  OD       0        EC to enable Fingerprint power, high active
     * IO_04  FPR_RSVD                   I        x        Reserved for Fingerprint side band control
     * IO_05  USBC_DBG0_EN               O        0        EC to enable switch for usbc0 sbu bypass, high active.
     * IO_06  TPNL_EN                    OD       0        EC to enable Touch panel function, high active
     * IO_07  TPNL_PWR_EN                OD       0        EC to enable Touch panel power, high active
     * IO_08  USB6_MUX_BT#_TPNL_SEL      O        0        EC to select USB6 routing, [Birman: low-BT, high-TPNL]; [Korat: low-TPNL, high-BT]
     * IO_09  USB5_MUX_FPR#_GBE_SEL      O        1        EC to select USB5 routing, [Birman: low-Fingerprint, high-GbE]; [Korat: low-GbE, high-Fingerprint]
     * IO_10  USB_CAM_PWREN              O        0        EC to enable USB CAM power, high active
     * IO_11  WWAN_PWREN                 OD       0        EC to enable WWAN power, high active; Alias as M2_SSD3_PWREN on Birman SLT
     * IO_12  WLAN_PWREN                 OD       0        EC to enable WLAN power, high active; Alias as M2_SSD4_PWREN on Birman SLT
     * IO_13  SD_PWREN                   OD       0        EC to enable SD controller power, high active
     * IO_14  M2_SSD0_PWREN              OD       0        EC to enable M.2 SSD0 power, high active
     * IO_15  LOM_PWREN                  OD       0        EC to enable LOM power, high active
     */
    dev_pca9535_init( IOEXP_I2C_ADDR_U148_I2C2_0x22,
	                  IOEXP_I2C_PORT_U148_I2C2_0x22,
	                  IOEXP_MASK_O___U148_I2C2_0x22,
	                  IOEXP_MASK_OD__U148_I2C2_0x22,
	                  IOEXP_MASK_POR_U148_I2C2_0x22 );

    /*
     * U98, Slv_0x26, I2C_2
     *
     *        NetName                    BufType  POR_Def  Comment
     * IO_00  GBE_LANE#_WWAN_LANE1_SW    OD       0        GBE and WWAN lane1 switch
     * IO_01  SD_LANE#_WLAN_LANE1_SW     OD       0        SD and WLAN lane1 switch
     * IO_02  EC_WLAN_WIFI_RST           O        0        To reset WLAN module, high active
     * IO_03  TPAD_FW_SEC                O        0        for reprogramming the FW image on the touchpad,default low, high active
     * IO_04  I2C_MUX_OE#                OD       1        EC control to gate I2C MUX chip output enable, low to enable output; Drive I2C_MUX_OE# to low when APU_SYS_PWRGD is asserted
     * IO_05  GBE_S0_PWR_EN              OD       0        EC to control GbE S0 domain power enable
     * IO_06  SD_MAIN_PWR_EN             OD       0        EC to control SD S0 domain power enable
     * IO_07  CAM_FW_UPDATE_WP#          O        0        Camera FW update write protect. Low active, low for normal operation
     * IO_08  EDP_SMUX_PWM_EN            O        0        Smart MUX PWM control
     * IO_09  EDP_SMUX_BL_ON             O        0        Smart MUX back light on
     * IO_10  EDP_SMUX_PNL_RST#          O        0        Smart MUX panel reset
     * IO_11  EDP_SMUX_PWM_MUX_SEL       O        0        Smart MUX PWM mux control
     * IO_12  WWAN_WLAN_PE_MUX_PD        O        1        (Birman_ONLY) WWAN/WLAN PCIe mux power down
     * IO_13  NFC_I2C_BUFF_EN            OD       1        EC to control NFC I2C buffer enable, high active
     * IO_14  UART0_WLAN#_HDR_SEL        OD       1        UART0 MUX control. High-UART HDR [Default]; Low-WLAN
     * IO_15  IR_LED_VIN_PWR_EN          O        0        IR_LED power control for MIPI IR CAM. High - Enable; Low - Disable.
     */
    dev_pca9535_init( IOEXP_I2C_ADDR_U98_I2C2_0x26,
	                  IOEXP_I2C_PORT_U98_I2C2_0x26,
	                  IOEXP_MASK_O___U98_I2C2_0x26,
	                  IOEXP_MASK_OD__U98_I2C2_0x26,
	                  IOEXP_MASK_POR_U98_I2C2_0x26 );

    /*
     * U38, Slv_0x23, I2C_2
     *
     *        NetName                    BufType  POR_Def  Comment
     * IO_00  APU_VDDCORE_LED_ON_EC      I        x        Reserved for Vcore LED
     * IO_01  APU_VDDCORE_HIGH_EC        I        x        Reserved for Vcore LED
     * IO_08  TPAD_I2C_BUFF_EN           OD       1        EC to control TPAD I2C buffer enable, high active
     * IO_09  TPNL_I2C_BUFF_EN           OD       1        EC to control TPNL I2C buffer enable, high active
     * IO_10  I2C_LLT_GATE#              O        1        EC control to gate SFH 3V3 route path, low active
     * IO_11  USBC_DBG1_EN               O        0        EC to enable switch for usbc1 sbu bypass, high active.
     * IO_12  ESP32_SW3_R                O        0        reserved GPIO to ESP32
     * IO_13  USBA_PWR_EN                O        1        Load Switch EN for all USBA port
     * IO_14  3.3V_SENSE_EN              O        0        3.3V_SENSE_enable, NC reserved
     */
    dev_pca9535_init( IOEXP_I2C_ADDR_U38_I2C2_0x23,
										IOEXP_I2C_PORT_U38_I2C2_0x23,
										IOEXP_MASK_O___U38_I2C2_0x23,
										IOEXP_MASK_OD__U38_I2C2_0x23,
										IOEXP_MASK_POR_U38_I2C2_0x23 );

}

/**
 * @brief Init the IOEXP when it is powered on. (power rail in EC_3V3)
 */
void board_ioexp_initIoExp0()
{
	/* XRA1201 is used, need to set the interrupt mask compared with PCA9535. Others are same */

    gpio_interrupt_configure_pin(I2C_EXP_INT0_N, GPIO_INT_DISABLE); // disable interrupt of GPIO042 (IO_EXP0_INT_Handler)

    /*
     * U147, Slv_0x27, I2C_0
     *
     *        NetName                    BufType  POR_Def  Comment
     * IO_00  AC_330W_PRSNT              I        x        Low when using 330W adaptor.
     * IO_01  DC_S5_ALW_EN_CTRL          I        x        High: ALW POWER ON IN DC MODE; Low: ALW POWER OFF IN DC MODE(default)
     * IO_02  FCHDEBUGBUS_EN             I        x        Notify EC that FCH debug mode is enabled, high active
     * IO_03  DBG_CARD_PSNT#_3V3         I        x        To notify EC, the FPGA debug card is present. low active
     * IO_04  LID_CLOSED#                I        x        Notify EC that Lid is closed, low active
     * IO_05  DOCK_IN#                   I        x        Notify EC,dock is present, low active
     * IO_06  WWAN_RADIO_SW#             I        x        Notify EC to toggle enable/disable WIFI radio, falling edge active
     * IO_07  WIFI_RADIO_SW#             I        x        Notify EC to toggle enable/disable WIFI radio, falling edge active
     * IO_08  WLAN_IO33#_IO18_SEL        I        x        Notify EC the M.2 WLAN card I/O level. Low --3.3V level, High -- 1.8V level
     * IO_09  EXT_TALERT#                I        x        To nofity EC, an overheating event is occurred. low active
     * IO_10  DIGIT_DISP_SW              I        x        Notify EC to toggle debug post code or Board basic info, falling edge active
     * IO_11  RSVD_U147_11               I        x
     * IO_12  RSVD_U147_12               I        x
     * IO_13  CHG_PROCHOT#2              I        x        Notify EC that charger2 is overheating, low active
     * IO_14  CHG_PROCHOT#1              I        x        Notify EC that charger1 is overheating, low active
     * IO_15  EVAL_NEW#_LEGACY           I        x        To notify EC, New or Legacy Eval card is used. low--new, high--legacy.
     */
    dev_pca9535_init( IOEXP_I2C_ADDR_U147_I2C0_0x27,
	                  IOEXP_I2C_PORT_U147_I2C0_0x27,
	                  IOEXP_MASK_O___U147_I2C0_0x27,
	                  IOEXP_MASK_OD__U147_I2C0_0x27,
	                  IOEXP_MASK_POR_U147_I2C0_0x27 );

	// Read initial status of DC_S5_ALW_EN_CTRL
	g_S5AlwEnFlag = ioexp_get(ex_DC_S5_ALW_EN_CTRL);

	// set the interrupt mask
	dev_pca9535_intEnable(IOEXP_I2C_ADDR_U147_I2C0_0x27, IOEXP_I2C_PORT_U147_I2C0_0x27);
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP0 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp0 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U140_I2C2_0x25, IOEXP_I2C_PORT_U140_I2C2_0x25, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U140_I2C2_0x25, IOEXP_I2C_PORT_U140_I2C2_0x25, 0x00FF, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP1 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp1 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    static uint16_t retVal = 0;
    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U140_I2C2_0x25, IOEXP_I2C_PORT_U140_I2C2_0x25, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = ((uint16_t)(*pui8Data)) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U140_I2C2_0x25, IOEXP_I2C_PORT_U140_I2C2_0x25, 0xFF00, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP2 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp2 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
     uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U141_I2C2_0x21, IOEXP_I2C_PORT_U141_I2C2_0x21, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U141_I2C2_0x21, IOEXP_I2C_PORT_U141_I2C2_0x21, 0x00FF, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP3 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp3 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
     uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U141_I2C2_0x21, IOEXP_I2C_PORT_U141_I2C2_0x21, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = ((uint16_t)(*pui8Data)) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U141_I2C2_0x21, IOEXP_I2C_PORT_U141_I2C2_0x21, 0xFF00, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP4 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp4 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U147_I2C0_0x27, IOEXP_I2C_PORT_U147_I2C0_0x27, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U147_I2C0_0x27, IOEXP_I2C_PORT_U147_I2C0_0x27, 0x00FF, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP5 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp5 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U147_I2C0_0x27, IOEXP_I2C_PORT_U147_I2C0_0x27, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = ((uint16_t)(*pui8Data)) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U147_I2C0_0x27, IOEXP_I2C_PORT_U147_I2C0_0x27, 0xFF00, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP6 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp6 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U148_I2C2_0x22, IOEXP_I2C_PORT_U148_I2C2_0x22, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U148_I2C2_0x22, IOEXP_I2C_PORT_U148_I2C2_0x22, 0x00FF, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP7 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp7 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U148_I2C2_0x22, IOEXP_I2C_PORT_U148_I2C2_0x22, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = ((uint16_t)(*pui8Data)) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U148_I2C2_0x22, IOEXP_I2C_PORT_U148_I2C2_0x22, 0xFF00, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP8 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp8 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U98_I2C2_0x26, IOEXP_I2C_PORT_U98_I2C2_0x26, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U98_I2C2_0x26, IOEXP_I2C_PORT_U98_I2C2_0x26, 0x00FF, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP9 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp9 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U98_I2C2_0x26, IOEXP_I2C_PORT_U98_I2C2_0x26, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = ((uint16_t)(*pui8Data)) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U98_I2C2_0x26, IOEXP_I2C_PORT_U98_I2C2_0x26, 0xFF00, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP10 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp10 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

		if (isRead) {
				retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U38_I2C2_0x23 & 0x7F, IOEXP_I2C_PORT_U38_I2C2_0x23, 0x00FF);
				if (pui8Data) *pui8Data = retVal & 0xFF;
		} else if (!pui8Data){
				return;
		} else {
				retVal = *pui8Data;
				dev_pca9535_setOutput(IOEXP_I2C_ADDR_U38_I2C2_0x23 & 0x7F, IOEXP_I2C_PORT_U38_I2C2_0x23, 0x00FF, retVal);
		}
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP11 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp11 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U38_I2C2_0x23, IOEXP_I2C_PORT_U38_I2C2_0x23, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = ((uint16_t)(*pui8Data)) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U38_I2C2_0x23, IOEXP_I2C_PORT_U38_I2C2_0x23, 0xFF00, retVal);
    }
}

/**
 * @brief ACPI ECRAM callback handler for IOEXP12 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp12 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{

}

/**
 * @brief ACPI ECRAM callback handler for IOEXP13 (8 ioexp pins)
 *
 * @param     isRead:     True is read and false is write
 * @param     ui8Idx:     The ECRAM index
 * @param     pui8Data:   Read and write data buffer
 */
void board_ioexp_AcpiHandler_IOExp13 (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
{

}


