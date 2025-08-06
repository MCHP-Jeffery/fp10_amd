/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include "board_ioexp.h"
#include "board_id.h"
#include "dev_utility.h"
#include "f_nv_options.h"
#include "dev_pca9535.h"
#include "app_acpi.h"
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
void board_ioexp_initIoExp(void)
{
	uint16_t tmp_o, tmp_od, tmp_por;
	uint32_t nvdcMode;

/**
 * U117, Slv_0x21, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  TPM_S0I3#                  OD       1        EC to drive this signal low in S0i3 state
 * IO_01  TPM_PWR_EN                 OD       1        EC to enable TPM power, high active
 * IO_02  DT_PWREN                   OD       1        EC to enable DT slot power, high active
 * IO_03  DP0_HPD                    OD       1        EC to drive this signal High/Low to mimic Plug-in/ Plug-out
 * IO_04  DP1_HPD                    OD       1        EC to drive this signal High/Low to mimic Plug-in/ Plug-out
 * IO_05  WWAN_MODULE_RST#           OD       1        To reset WWAN module, high active
 * IO_06  ADAPTER_OFF_EC             O        0        High to gating adapter source, low to allow adapter source to source system
 * IO_07  DC_S5_ALW_EN_CTRL          I        x        High: ALW POWER ON IN DC MODELow: ALW POWER OFF IN DC MODE(default)
 * IO_08  SMBUS0_BUFF_EN             OD       1        EC to enable SMBus0 buffer, high active
 * IO_09  SMBUS1_BUFF_EN             OD       1        EC to enable SMBus1 buffer, high active
 * IO_10  MUX0_S1                    O        0        To control 4:1 I2C MUX0 routing, combine with MUX0_S0
 * IO_11  MUX0_S0                    O        0        To control 4:1 I2C MUX0 routing, combine with MUX0_S1
 * IO_12  MUX1_S1                    O        0        To control 4:1 I2C MUX1 routing, combine with MUX1_S0
 * IO_13  MUX1_S0                    O        1        To control 4:1 I2C MUX1 routing, combine with MUX1_S1
 * IO_14  MUX2_S1                    O        0        To control 4:1 I2C MUX2 routing, combine with MUX2_S0
 * IO_15  MUX2_S0                    O        0        To control 4:1 I2C MUX2 routing, combine with MUX2_S1
 */
	tmp_o   = IOEXP_MASK_O___U117_I2C2_0x21;
	tmp_od  = IOEXP_MASK_OD__U117_I2C2_0x21;
	tmp_por = IOEXP_MASK_POR_U117_I2C2_0x21;

	if (BRDID_isRE) {
		tmp_o   |=   IOEXP_BitMask(EC_WLAN_WIFI_RST);
		tmp_od  &= ~ IOEXP_BitMask(EC_WLAN_WIFI_RST);
		tmp_por &= ~ IOEXP_BitMask(EC_WLAN_WIFI_RST);
		
		tmp_o   &= ~ IOEXP_BitMask(ex_I2C_LLT_GATEn);
		tmp_od  |=   IOEXP_BitMask(ex_I2C_LLT_GATEn);
		tmp_por |=   IOEXP_BitMask(ex_I2C_LLT_GATEn);
	}
    if (BRDID_is_Lilac_RE)
    {
		tmp_o   &= ~ IOEXP_BitMask(ex_X1_SLOT_PWREN);
		tmp_od  |=   IOEXP_BitMask(ex_X1_SLOT_PWREN);
		tmp_por &= ~ IOEXP_BitMask(ex_X1_SLOT_PWREN);
    }

	GET_NV_OPTIONS(chg_UseNvdcMode, nvdcMode);
	/* Ensure ex_DT_PWREN is set to 0 in Bypass mode */
	dev_pca9535_init( IOEXP_I2C_ADDR_U117_I2C2_0x21,
	                  IOEXP_I2C_PORT_U117_I2C2_0x21,
	                  tmp_o,
	                  tmp_od,
	                  tmp_por & ((!nvdcMode) ? (~ IOEXP_BitMask(ex_DT_PWREN)) : 0xFFFFFFFF) );

/**
 * U124, Slv_0x22, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  TPAD_DISABLE#              OD       1        To disable touch pad, low active
 * IO_01  FPR_LOCK#                  OD       1        When active, Finger print enters low power state, should be High for normal operation
 * IO_02  FPR_OFF#                   OD       1        High to enable wake up function, low to disable wake up function
 * IO_03  FPR_PWREN                  OD       1        EC to enable Fingerprint power, high active
 * IO_04  FPR_RSVD                   I        x        Reserved for Fingerprint side band control
 * IO_05  M2_SSD1_PWREN              OD       1        EC to enable M2 SSD1 power, high active
 * IO_06  TPNL_EN                    OD       1        EC to enable Touch panel function, high active
 * IO_07  TPNL_PWR_EN                OD       1        EC to enable Touch panel power, high active
 * IO_08  ODD_PWR_EN                 OD       1        (Lilac Only) EC to enable ODD power, high active
 * IO_09  HDD_PWR_EN                 OD       1        (Lilac Only) EC to enable HDD power, high active
 * IO_10  USB_CAM_PWREN              O        1        EC to enable USB CAM power, high active
 * IO_11  WWAN_PWREN                 OD       1        EC to enable WWAN power, high active
 * IO_12  WLAN_PWREN                 OD       1        EC to enable WLAN power, high active
 * IO_13  SD_PWREN                   OD       1        EC to enable SD controller power, high active
 * IO_14  M2_SSD0_PWREN              OD       1        EC to enable M.2 SSD0 power, high active
 * IO_15  LOM_PWREN                  OD       1        EC to enable LOM power, high active
 */
	tmp_o   = IOEXP_MASK_O___U124_I2C2_0x22;
	tmp_od  = IOEXP_MASK_OD__U124_I2C2_0x22;
	tmp_por = IOEXP_MASK_POR_U124_I2C2_0x22;
	/**
	 * Patch the pin setting of FPR_RSVD (INPUT)
	 * KD RESPIN it as ex_PROCHOTn_BPMODE_EN_LilacKD (Pp_1)
	 */
	if (BRDID_is_Lilac_RE) {
		tmp_o   |=   IOEXP_BitMask(ex_PROCHOTn_BPMODE_EN_LilacKD);
		tmp_od  &= ~ IOEXP_BitMask(ex_PROCHOTn_BPMODE_EN_LilacKD);
		tmp_por |=   IOEXP_BitMask(ex_PROCHOTn_BPMODE_EN_LilacKD);
	}
	dev_pca9535_init( IOEXP_I2C_ADDR_U124_I2C2_0x22,
	                  IOEXP_I2C_PORT_U124_I2C2_0x22,
	                  tmp_o,
	                  tmp_od,
	                  tmp_por );

/**
 * U116, Slv_0x23, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  WL_RADIO_DISABLE#          OD       1        To disable WLAN's raido, low active
 * IO_01  BAT_LED#                   OD       1        Battery LED
 * IO_02  BT_RADIO_DISABLE#          OD       1        To disable Bluetooth radio, low active
 * IO_03  KBC_LOW_BAT#               OD       1        To notify APU, to enter low battary mode, low active
 * IO_04  M2_BT_WAKE                 O        0        EC to wake Blue Tooth module. HIGH active
 * IO_05  GNSS_RADIO_DISABLE#        OD       1        To disable WWAN's GNSS raido, low active
 * IO_06  MAIN_RADIO_DISABLE#        OD       1        To disable WWAN's radio, low active
 * IO_07  WWAN_CARD_POWER_OFF#       OD       1        To control WWAN power on/off
 * IO_08  DEPOP_MUTE#                O        0        To mute codec POP noise
 * IO_09  DT#_M2SSD1_SW              OD       1        To switch between DT and M2 SSD1, LOW = DT, HIGH = M2SSD1
 * IO_10  PWRGRP_WALLE#_MP2_SEL      O        0        To control SPDT switch, low--WALLE, devices, high--APU MP2
 * IO_11  EVAL_EC_SMBUS1#_SW         OD       0        To switch between EC and APU SMBus1, LOW= SMBUS1, HIGH= EC
 * IO_12  WWAN#_X1_SW                OD       0        To switch between WWAN and X1 SLOT, LOW= WWAN, HIGH= X1 slot
 * IO_13  ODD#_M2SSD1_SW             OD       0        (Lilac Only) To switch between ODD and M2SSD1, LOW= ODD, HIGH= M2SSD1
 * IO_14  M2SSD1#_HDD_DT_SW          OD       0        Switching lanes between M2SSD1 and HDD (Lilac) or DT (Mayan), LOW = M2SSD1
 * IO_15  WWAN#_LOM_SW               OD       1        To switch between WWAN and LOM, LOW= WWAN, HIGH= LOM
 */
	tmp_o   = IOEXP_MASK_O___U116_I2C2_0x23;
	tmp_od  = IOEXP_MASK_OD__U116_I2C2_0x23;
	tmp_por = IOEXP_MASK_POR_U116_I2C2_0x23;
	/**
	 * Patch the pin setting of ex_ODDn_M2SSD1_SW (OD_0)
	 * KD RESPIN it as ex_PROCHOTn_BPMODE_EN_MayanKD (Pp_1)
	 */
	if (BRDID_is_Mayan_RE) {
		tmp_o   |=   IOEXP_BitMask(ex_PROCHOTn_BPMODE_EN_MayanKD);
		tmp_od  &= ~ IOEXP_BitMask(ex_PROCHOTn_BPMODE_EN_MayanKD);
		tmp_por |=   IOEXP_BitMask(ex_PROCHOTn_BPMODE_EN_MayanKD);
	}

    if (BRDID_isRE){
		tmp_o   |=   (IOEXP_BitMask(ex_WL_RADIO_DISABLEn_RE) | IOEXP_BitMask(ex_BT_RADIO_DISABLEn_RE));
		tmp_od  &= ~ (IOEXP_BitMask(ex_WL_RADIO_DISABLEn_RE) | IOEXP_BitMask(ex_BT_RADIO_DISABLEn_RE));
		tmp_por |= ~ (IOEXP_BitMask(ex_WL_RADIO_DISABLEn_RE) | IOEXP_BitMask(ex_BT_RADIO_DISABLEn_RE));
    }

	dev_pca9535_init( IOEXP_I2C_ADDR_U116_I2C2_0x23,
	                  IOEXP_I2C_PORT_U116_I2C2_0x23,
	                  tmp_o,
	                  tmp_od,
	                  tmp_por );

/**
 * U5503, Slv_0x26, I2C_2 - !! Mayan/Lilac DAP only !!
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  6133_CARD1_1_0_R           O        0        6133 CARD CHANNL1 config_0
 * IO_01  6133_CARD1_2_0_R           O        0        6133 CARD CHANNL2 config_0
 * IO_02  6133_CARD1_3_0_R           O        0        6133 CARD CHANNL3config_0
 * IO_03  6133_CARD1_4_0_R           O        0        6133 CARD CHANNL4 config_0
 * IO_04  6133_CARD1_5_0_R           O        0        6133 CARD1 CHANNL5 config_0
 * IO_05  6133_CARD1_6_0_R           O        0        6133 CARD1 CHANNL6 config_0
 * IO_06  6133_CARD1_7_0_R           O        0        6133 CARD1 CHANNL7 config_0
 * IO_08  6133_CARD1_1_1_R           O        0        6133 CARD1 CHANNL1 config_1
 * IO_09  6133_CARD1_2_1_R           O        0        6133 CARD1 CHANNL2 config_1
 * IO_10  6133_CARD1_3_1_R           O        0        6133 CARD1 CHANNL3config_1
 * IO_11  6133_CARD1_4_1_R           O        0        6133 CARD1 CHANNL4 config_1
 * IO_12  6133_CARD1_5_1_R           O        0        6133 CARD1 CHANNL5 config_1
 * IO_13  6133_CARD1_6_1_R           O        0        6133 CARD1 CHANNL6 config_1
 * IO_14  6133_CARD1_7_1_R           O        0        6133 CARD1 CHANNL7 config_1
 */
	if (BRDID_isDAP) {
		dev_pca9535_init( IOEXP_I2C_ADDR_U5503_I2C2_0x26,
											IOEXP_I2C_PORT_U5503_I2C2_0x26,
											IOEXP_MASK_O___U5503_I2C2_0x26,
											IOEXP_MASK_OD__U5503_I2C2_0x26,
											IOEXP_MASK_POR_U5503_I2C2_0x26 );
	}

/**
 * U5510, Slv_0x27, I2C_2 - !! Mayan/Lilac DAP only !!
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  CARD6_CH5_IN_0_R           O        0        6133 CARD6 CHANNL5 _MUX2_config_0
 * IO_01  CARD6_CH2_IN_R             O        0        6133 CARD6 CHANNL2 _MUX2_config
 * IO_08  CARD6_CH5_IN_1_R           O        0        6133 CARD6 CHANNL5 _MUX2_config_1
 */
	if (BRDID_isDAP && (BRDID_isMayan || BRDID_isMayan_KD)) {
		dev_pca9535_init( IOEXP_I2C_ADDR_U5510_I2C2_0x27,
											IOEXP_I2C_PORT_U5510_I2C2_0x27,
											IOEXP_MASK_O___U5510_I2C2_0x27,
											IOEXP_MASK_OD__U5510_I2C2_0x27,
											IOEXP_MASK_POR_U5510_I2C2_0x27 );
	}

	/* Read initial status of DC_S5_ALW_EN_CTRL */
    if (!BRDID_isRE)
    {
	    g_S5AlwEnFlag = ioexp_get(ex_DC_S5_ALW_EN_CTRL);
    }
}

/**
 * @brief Init the IOEXP when it is powered on. (power rail in EC_3V3)
 */
void board_ioexp_initIoExp0()
{
	uint16_t tmp_o, tmp_od, tmp_por;

    gpio_interrupt_configure_pin(I2C_EXP_INT0_N, GPIO_INT_DISABLE); // disable interrupt of GPIO042 (IO_EXP0_INT_Handler)

    /**
     * U121, Slv_0x20, I2C_0
     *
     *        NetName                    BufType  POR_Def  Comment
     * IO_00  XGBE_CTRL2_3V3             O        0        Reserved for XGBE side band control
     * IO_01  XGBE_CTRL1_3V3             O        0        Reserved for XGBE side band control
     * IO_02  FCHDEBUGBUS_EN             I        x        Notify EC that FCH debug mode is enabled, high active
     * IO_03  DBG_CARD_PSNT#_3V3         I        x        To notify EC, the FPGA debug card is present. low active
     * IO_04  LID_CLOSED#                I        x        Notify EC that Lid is closed, low active
     * IO_05  DOCK_IN#                   I        x        Notify EC,dock is present, low active
     * IO_06  WWAN_RADIO_SW#             I        x        Notify EC to toggle enable/disable WIFI radio, falling edge active
     * IO_07  WIFI_RADIO_SW#             I        x        Notify EC to toggle enable/disable WIFI radio, falling edge active
     * IO_08  ALERT#_M2_SSD_3V3          I        x        Notify EC that M.2 SSD0 (I2C slave) need service from EC
     * IO_09  EXT_TALERT#                I        x        To nofity EC, an overheating event is occurred. low active
     * IO_10  DIGIT_DISP_SW              I        x        Notify EC to toggle debug post code or Board basic info, falling edge active
     * IO_11  EVAL_PRSNT#_EC             I        x        Notify EC,Eval Card is present, low active
     * IO_12  M2_SSD1_PEDET              I        x        Notify EC the M.2 SSD1 type, low--SATA SSD, high--PCIE SSD
     * IO_13  EVAL_NEW#_LEGACY           I        x        To notify EC, New or Legacy Eval card is used. low--new, high--legacy.
     * IO_14  ODD_PLUGIN#                I        x        (Lilac/I) ODD_PLUGIN#; (Mayan) FP7_PKG_IDENTIFICATION
     * IO_15  FCH_ODD_DA#                I(/O)    x        (Lilac/I) Notify EC that ODD device attention is assert, low active; (Mayan/O) MEMQ_SHOOTING_EC_APU
     */
    /* !! NOTE !! the mask below is for Lilac, on Mayan it should patch IO_15 as Output when detect the socket. */

    if (BRDID_is_Lilac_RE)
    {
		tmp_o   &= ~ (IOEXP_BitMask(ex_UART0_INTn_EC_UDC));
		tmp_od  |=   (IOEXP_BitMask(ex_UART0_INTn_EC_UDC));
		tmp_por |=   (IOEXP_BitMask(ex_UART0_INTn_EC_UDC));
    }
    
    if (BRDID_isRE){
		tmp_o   &= ~ (IOEXP_BitMask(ex_DC_S5_ALW_EN_CTRL_KD_RE));
		tmp_od  &= ~ (IOEXP_BitMask(ex_DC_S5_ALW_EN_CTRL_KD_RE));
		tmp_por &= ~ (IOEXP_BitMask(ex_DC_S5_ALW_EN_CTRL_KD_RE));
    }

	dev_pca9535_init( IOEXP_I2C_ADDR_U121_I2C0_0x20,
	                  IOEXP_I2C_PORT_U121_I2C0_0x20,
	                  IOEXP_MASK_O___U121_I2C0_0x20,
	                  IOEXP_MASK_OD__U121_I2C0_0x20,
	                  IOEXP_MASK_POR_U121_I2C0_0x20 );

    /* Read initial status of DC_S5_ALW_EN_CTRL */
    if (BRDID_isRE)
    {
    	g_S5AlwEnFlag = ioexp_get(ex_DC_S5_ALW_EN_CTRL_KD_RE);
    }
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
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U117_I2C2_0x21, IOEXP_I2C_PORT_U117_I2C2_0x21, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;

        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U117_I2C2_0x21, IOEXP_I2C_PORT_U117_I2C2_0x21, 0x00FB, retVal);
#ifdef CONFIG_BATTERY_MANAGEMENT
       /*
         * Separate ex_DT_PWREN (PLAT-76765)
         */
        board_smtbty_setSlotPwr(ex_DT_PWREN, retVal & IOEXP_BitMask(ex_DT_PWREN));
#endif /* CONFIG_BATTERY_MANAGEMENT */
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
    uint16_t retVal = 0;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U117_I2C2_0x21, IOEXP_I2C_PORT_U117_I2C2_0x21, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = (uint16_t)(*pui8Data) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U117_I2C2_0x21, IOEXP_I2C_PORT_U117_I2C2_0x21, 0xFF00, retVal);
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
    uint16_t writeMask = 0x00FF;
    extern uint8_t g_smartMuxSetting;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U124_I2C2_0x22, IOEXP_I2C_PORT_U124_I2C2_0x22, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        if (BRDID_is_Lilac_RE &&  (g_smartMuxSetting != 3)) {
            writeMask &= ~ cbit(4); /* Pin #4 RO - ex_PROCHOTn_BPMODE_EN_LilacKD until Q171 is replaced */
        }

		/**
		 * g_smartMuxSetting:
		 *    0 - SmartMax disabled
		 *    1 - SmartMax 1.0 Case 1
		 *    2 - SmartMax 1.0 Case 2
		 *    3 - SmartMax 1.5+, pins are set to Pp and controlled by BIOS.
		 */
        if (1 == g_smartMuxSetting || 2 == g_smartMuxSetting) {
            writeMask &= ~0x1E;     /* Pin #1 ~ #4 are readonly if SmartMux 1.0 is enabled */
        }
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U124_I2C2_0x22, IOEXP_I2C_PORT_U124_I2C2_0x22, writeMask, retVal);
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
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U124_I2C2_0x22, IOEXP_I2C_PORT_U124_I2C2_0x22, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = (uint16_t)(*pui8Data) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U124_I2C2_0x22, IOEXP_I2C_PORT_U124_I2C2_0x22, 0xFF00, retVal);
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
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U116_I2C2_0x23, IOEXP_I2C_PORT_U116_I2C2_0x23, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U116_I2C2_0x23, IOEXP_I2C_PORT_U116_I2C2_0x23, 0x00FF, retVal);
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
    uint16_t writeMask = 0xFF00;

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U116_I2C2_0x23, IOEXP_I2C_PORT_U116_I2C2_0x23, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        if (BRDID_is_Mayan_RE) {
            writeMask &= ~ cbit(13); // Pin #13 RO - ex_PROCHOTn_BPMODE_EN_MayanKD // until Q171 is replaced
        }
        retVal = (uint16_t)(*pui8Data) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U116_I2C2_0x23, IOEXP_I2C_PORT_U116_I2C2_0x23, writeMask, retVal);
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
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U121_I2C0_0x20, IOEXP_I2C_PORT_U121_I2C0_0x20, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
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
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U121_I2C0_0x20, IOEXP_I2C_PORT_U121_I2C0_0x20, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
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

    if (!BRDID_isDAP) {
        return;
    }

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U5503_I2C2_0x26, IOEXP_I2C_PORT_U5503_I2C2_0x26, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U5503_I2C2_0x26, IOEXP_I2C_PORT_U5503_I2C2_0x26, 0x00FF, retVal);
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

    if (!BRDID_isDAP) {
        return;
    }

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U5503_I2C2_0x26, IOEXP_I2C_PORT_U5503_I2C2_0x26, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = (uint16_t)(*pui8Data) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U5503_I2C2_0x26, IOEXP_I2C_PORT_U5503_I2C2_0x26, 0xFF00, retVal);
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

    if (! (BRDID_isDAP && (BRDID_isMayan || BRDID_isMayan_KD)) ) {
        return;
    }

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U5510_I2C2_0x27, IOEXP_I2C_PORT_U5510_I2C2_0x27, 0x00FF);
        if (pui8Data) *pui8Data = retVal & 0xFF;
    } else if (!pui8Data){
        return;
    } else {
        retVal = *pui8Data;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U5510_I2C2_0x27, IOEXP_I2C_PORT_U5510_I2C2_0x27, 0x00FF, retVal);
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

    if (! (BRDID_isDAP && (BRDID_isMayan || BRDID_isMayan_KD)) ) {
        return;
    }

    if (isRead) {
        retVal = dev_pca9535_smartRead(IOEXP_I2C_ADDR_U5510_I2C2_0x27, IOEXP_I2C_PORT_U5510_I2C2_0x27, 0xFF00);
        if (pui8Data) *pui8Data = retVal >> 8;
    } else if (!pui8Data){
        return;
    } else {
        retVal = (uint16_t)(*pui8Data) << 8;
        dev_pca9535_setOutput(IOEXP_I2C_ADDR_U5510_I2C2_0x27, IOEXP_I2C_PORT_U5510_I2C2_0x27, 0xFF00, retVal);
    }
    /* workaround for the TPM_PWREN. It is always high */
	IOEXP_BatchStart;
	IOEXP_BatchSet(ex_TPM_PWR_EN,    1);
	IOEXP_BatchEnd;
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


