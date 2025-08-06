/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#ifndef __BOARD_IOEXPTABLE_H__
#define __BOARD_IOEXPTABLE_H__

#define _SN(x)        (((x) & 0x7Ful) << 25)
#define PSN(p)        (((p) >> 25) & 0x7F)
#define ex_OD_1    ((1 << 16) | (3 << 5))  // [6:5]   2'b11 Open Drain
#define ex_OD_0    ((0 << 16) | (3 << 5))  // [16]    POR setting  (HIGH/LOW)
#define ex_O_1     ((1 << 16) | (2 << 5))  // [6:5]   2'b10 Output
#define ex_O_0     ((0 << 16) | (2 << 5))  // [16]    POR setting  (HIGH/LOW)
#define IO_EXP_FLG    (3ul << 14)            // 0 - Native; 1 - Dummy; 2 - Null; 3 - IO_EXP
#define ex_IN_INTR              (1 << 5)   // [6:5]   2'b01 Input+INT_EN
#define ex_INPUT                (0 << 5)   // [6:5]   2'b00 Input
/*      ex NET NAME                    SEQ  |            | BUF_TYPE   |  I2C PORT  | I2C SPEED | SLAVE ADDR  | idx */
#define ex_XGBE_CTRL2_3V3        ( _SN(  0) | IO_EXP_FLG | ex_O_0     | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  0 )    // U121,  0 | Reserved for XGBE side band control
#define ex_XGBE_CTRL1_3V3        ( _SN(  1) | IO_EXP_FLG | ex_O_0     | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  1 )    // U121,  1 | Reserved for XGBE side band control
#define ex_FCHDEBUGBUS_EN        ( _SN(  2) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  2 )    // U121,  2 | Notify EC that FCH debug mode is enabled, high active
#define ex_DBG_CARD_PSNTn_3V3    ( _SN(  3) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  3 )    // U121,  3 | To notify EC, the FPGA debug card is present. low active
#define ex_LID_CLOSEDn           ( _SN(  4) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  4 )    // U121,  4 | Notify EC that Lid is closed, low active
#define ex_DOCK_INn              ( _SN(  5) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  5 )    // U121,  5 | Notify EC,dock is present, low active
#define ex_WWAN_RADIO_SWn        ( _SN(  6) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  6 )    // U121,  6 | Notify EC to toggle enable/disable WIFI radio, falling edge active
#define ex_WIFI_RADIO_SWn        ( _SN(  7) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  7 )    // U121,  7 | Notify EC to toggle enable/disable WIFI radio, falling edge active

#define ex_UART0_INTn_EC_UDC         ( _SN(  0) | IO_EXP_FLG | ex_OD_1    | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  0 )    // U121,  0 | UART0 interrupt from EC to UDC
#define ex_DC_S5_ALW_EN_CTRL_KD_RE   ( _SN(  1) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  1 )    // U121,  1 | High: ALW POWER ON IN DC MODE, Low: ALW POWER OFF IN DC MODE(default)

#define ex_ALERTn_M2_SSD_3V3     ( _SN(  8) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  8 )    // U121,  8 | Notify EC that M.2 SSD0 (I2C slave) need service from EC
#define ex_EXT_TALERTn           ( _SN(  9) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) |  9 )    // U121,  9 | To nofity EC, an overheating event is occurred. low active
#define ex_DIGIT_DISP_SW         ( _SN( 10) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) | 10 )    // U121, 10 | Notify EC to toggle debug post code or Board basic info, falling edge active
#define ex_EVAL_PRSNTn_EC        ( _SN( 11) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) | 11 )    // U121, 11 | Notify EC,Eval Card is present, low active
#define ex_M2_SSD1_PEDET         ( _SN( 12) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) | 12 )    // U121, 12 | Notify EC the M.2 SSD1 type, low--SATA SSD, high--PCIE SSD
#define ex_EVAL_NEWn_LEGACY      ( _SN( 13) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) | 13 )    // U121, 13 | To notify EC, New or Legacy Eval card is used. low--new, high--legacy.
#define ex_ODD_PLUGINn           ( _SN( 14) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) | 14 )    // U121, 14 | (Lilac/I) ODD_PLUGIN#; (Mayan) FP7_PKG_IDENTIFICATION
#define ex_FCH_ODD_DAn           ( _SN( 15) | IO_EXP_FLG | ex_IN_INTR | ( 3 << 21) | (2 << 18) | (0x20 << 7) | 15 )    // U121, 15 | (Lilac/I) Notify EC that ODD device attention is assert, low active; (Mayan/O) MEMQ_SHOOTING_EC_APU

#define ex_TPM_S0I3n             ( _SN( 16) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  0 )    // U117,  0 | EC to drive this signal low in S0i3 state
#define ex_TPM_PWR_EN            ( _SN( 17) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  1 )    // U117,  1 | EC to enable TPM power, high active
#define ex_DT_PWREN              ( _SN( 18) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  2 )    // U117,  2 | EC to enable DT slot power, high active
#define ex_DP0_HPD               ( _SN( 19) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  3 )    // U117,  3 | EC to drive this signal High/Low to mimic Plug-in/ Plug-out
#define ex_DP1_HPD               ( _SN( 20) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  4 )    // U117,  4 | EC to drive this signal High/Low to mimic Plug-in/ Plug-out
#define ex_WWAN_MODULE_RSTn      ( _SN( 21) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  5 )    // U117,  5 | To reset WWAN module, high active
#define ex_ADAPTER_OFF_EC        ( _SN( 22) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  6 )    // U117,  6 | High to gating adapter source, low to allow adapter source to source system
#define ex_DC_S5_ALW_EN_CTRL     ( _SN( 23) | IO_EXP_FLG | ex_INPUT   | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  7 )    // U117,  7 | High: ALW POWER ON IN DC MODELow: ALW POWER OFF IN DC MODE(default)


#define EC_WLAN_WIFI_RST         ( _SN( 19) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  3 )    // U117,  3 | EC to drive this signal to reset WIFI
#define ex_X1_SLOT_PWREN         ( _SN( 20) | IO_EXP_FLG | ex_OD_0    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  4 )    // U117,  4 | EC to enable DT X1 slot power, high active
#define ex_I2C_LLT_GATEn         ( _SN( 23) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  7 )    // U117,  7 | EC to disable I2C level shift function, low active
#define ex_SMBUS0_BUFF_EN        ( _SN( 24) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  8 )    // U117,  8 | EC to enable SMBus0 buffer, high active
#define ex_SMBUS1_BUFF_EN        ( _SN( 25) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x21 << 7) |  9 )    // U117,  9 | EC to enable SMBus1 buffer, high active
#define ex_MUX0_S1               ( _SN( 26) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x21 << 7) | 10 )    // U117, 10 | To control 4:1 I2C MUX0 routing, combine with MUX0_S0
#define ex_MUX0_S0               ( _SN( 27) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x21 << 7) | 11 )    // U117, 11 | To control 4:1 I2C MUX0 routing, combine with MUX0_S1
#define ex_MUX1_S1               ( _SN( 28) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x21 << 7) | 12 )    // U117, 12 | To control 4:1 I2C MUX1 routing, combine with MUX1_S0
#define ex_MUX1_S0               ( _SN( 29) | IO_EXP_FLG | ex_O_1     | ( 1 << 21) | (2 << 18) | (0x21 << 7) | 13 )    // U117, 13 | To control 4:1 I2C MUX1 routing, combine with MUX1_S1
#define ex_MUX2_S1               ( _SN( 30) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x21 << 7) | 14 )    // U117, 14 | To control 4:1 I2C MUX2 routing, combine with MUX2_S0
#define ex_MUX2_S0               ( _SN( 31) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x21 << 7) | 15 )    // U117, 15 | To control 4:1 I2C MUX2 routing, combine with MUX2_S1

#define ex_TPAD_DISABLEn         ( _SN( 32) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  0 )    // U124,  0 | To disable touch pad, low active
#define ex_FPR_LOCKn             ( _SN( 33) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  1 )    // U124,  1 | When active, Finger print enters low power state, should be High for normal operation
#define ex_FPR_OFFn              ( _SN( 34) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  2 )    // U124,  2 | High to enable wake up function, low to disable wake up function
#define ex_FPR_PWREN             ( _SN( 35) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  3 )    // U124,  3 | EC to enable Fingerprint power, high active
#define ex_FPR_RSVD              ( _SN( 36) | IO_EXP_FLG | ex_INPUT   | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  4 )    // U124,  4 | Reserved for Fingerprint side band control
#define ex_M2_SSD1_PWREN         ( _SN( 37) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  5 )    // U124,  5 | EC to enable M2 SSD1 power, high active
#define ex_TPNL_EN               ( _SN( 38) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  6 )    // U124,  6 | EC to enable Touch panel function, high active
#define ex_TPNL_PWR_EN           ( _SN( 39) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  7 )    // U124,  7 | EC to enable Touch panel power, high active
#define ex_PROCHOTn_BPMODE_EN_LilacKD  ((ex_FPR_RSVD & (~((1 << 16) | (3 << 5)))) | (ex_O_1))        // KD RESPIN U124 Pin #4
#define ex_ODD_PWR_EN            ( _SN( 40) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  8 )    // U124,  8 | (Lilac Only) EC to enable ODD power, high active
#define ex_HDD_PWR_EN            ( _SN( 41) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) |  9 )    // U124,  9 | (Lilac Only) EC to enable HDD power, high active
#define ex_USB_CAM_PWREN         ( _SN( 42) | IO_EXP_FLG | ex_O_1     | ( 1 << 21) | (2 << 18) | (0x22 << 7) | 10 )    // U124, 10 | EC to enable USB CAM power, high active
#define ex_WWAN_PWREN            ( _SN( 43) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) | 11 )    // U124, 11 | EC to enable WWAN power, high active
#define ex_WLAN_PWREN            ( _SN( 44) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) | 12 )    // U124, 12 | EC to enable WLAN power, high active
#define ex_SD_PWREN              ( _SN( 45) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) | 13 )    // U124, 13 | EC to enable SD controller power, high active
#define ex_M2_SSD0_PWREN         ( _SN( 46) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) | 14 )    // U124, 14 | EC to enable M.2 SSD0 power, high active
#define ex_LOM_PWREN             ( _SN( 47) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x22 << 7) | 15 )    // U124, 15 | EC to enable LOM power, high active

#define ex_WL_RADIO_DISABLEn     ( _SN( 48) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  0 )    // U116,  0 | To disable WLAN's raido, low active
#define ex_BAT_LEDn              ( _SN( 49) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  1 )    // U116,  1 | Battery LED
#define ex_BT_RADIO_DISABLEn     ( _SN( 50) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  2 )    // U116,  2 | To disable Bluetooth radio, low active
#define ex_KBC_LOW_BATn          ( _SN( 51) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  3 )    // U116,  3 | To notify APU, to enter low battary mode, low active
#define ex_M2_BT_WAKE            ( _SN( 52) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  4 )    // U116,  4 | EC to wake Blue Tooth module. HIGH active
#define ex_GNSS_RADIO_DISABLEn   ( _SN( 53) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  5 )    // U116,  5 | To disable WWAN's GNSS raido, low active
#define ex_MAIN_RADIO_DISABLEn   ( _SN( 54) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  6 )    // U116,  6 | To disable WWAN's radio, low active
#define ex_WWAN_CARD_POWER_OFFn  ( _SN( 55) | IO_EXP_FLG | ex_O_1     | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  7 )    // U116,  7 | To control WWAN power on/off

#define ex_DEPOP_MUTEn           ( _SN( 56) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  8 )    // U116,  8 | To mute codec POP noise
#define ex_DTn_M2SSD1_SW         ( _SN( 57) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  9 )    // U116,  9 | To switch between DT and M2 SSD1, LOW = DT, HIGH = M2SSD1
#define ex_PWRGRP_WALLEn_MP2_SEL ( _SN( 58) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x23 << 7) | 10 )    // U116, 10 | To control SPDT switch, low--WALLE, devices, high--APU MP2
#define ex_EVAL_EC_SMBUS1n_SW    ( _SN( 59) | IO_EXP_FLG | ex_OD_0    | ( 1 << 21) | (2 << 18) | (0x23 << 7) | 11 )    // U116, 11 | To switch between EC and APU SMBus1, LOW= SMBUS1, HIGH= EC
#define ex_WWANn_X1_SW           ( _SN( 60) | IO_EXP_FLG | ex_OD_0    | ( 1 << 21) | (2 << 18) | (0x23 << 7) | 12 )    // U116, 12 | To switch between WWAN and X1 SLOT, LOW= WWAN, HIGH= X1 slot
#define ex_ODDn_M2SSD1_SW        ( _SN( 61) | IO_EXP_FLG | ex_OD_0    | ( 1 << 21) | (2 << 18) | (0x23 << 7) | 13 )    // U116, 13 | (Lilac Only) To switch between ODD and M2SSD1, LOW= ODD, HIGH= M2SSD1
#define ex_M2SSD1n_HDD_DT_SW     ( _SN( 62) | IO_EXP_FLG | ex_OD_0    | ( 1 << 21) | (2 << 18) | (0x23 << 7) | 14 )    // U116, 14 | Switching lanes between M2SSD1 and HDD (Lilac) or DT (Mayan), LOW = M2SSD1
#define ex_WWANn_LOM_SW          ( _SN( 63) | IO_EXP_FLG | ex_OD_1    | ( 1 << 21) | (2 << 18) | (0x23 << 7) | 15 )    // U116, 15 | To switch between WWAN and LOM, LOW= WWAN, HIGH= LOM

#define ex_WL_RADIO_DISABLEn_RE     ( _SN( 48) | IO_EXP_FLG | ex_O_0    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  0 )    // U116,  0 | To disable WLAN's raido, high active
#define ex_BT_RADIO_DISABLEn_RE     ( _SN( 50) | IO_EXP_FLG | ex_O_0    | ( 1 << 21) | (2 << 18) | (0x23 << 7) |  2 )    // U116,  2 | To disable Bluetooth radio, high active
#define ex_PROCHOTn_BPMODE_EN_MayanKD  ((ex_ODDn_M2SSD1_SW & (~((1 << 16) | (3 << 5)))) | (ex_O_1))   // KD RESPIN U116 Pin #13
#define ex_6133_CARD1_1_0_R      ( _SN( 64) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  0 )    // U5503,  0 | 6133 CARD CHANNL1 config_0
#define ex_6133_CARD1_2_0_R      ( _SN( 65) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  1 )    // U5503,  1 | 6133 CARD CHANNL2 config_0
#define ex_6133_CARD1_3_0_R      ( _SN( 66) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  2 )    // U5503,  2 | 6133 CARD CHANNL3config_0
#define ex_6133_CARD1_4_0_R      ( _SN( 67) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  3 )    // U5503,  3 | 6133 CARD CHANNL4 config_0
#define ex_6133_CARD1_5_0_R      ( _SN( 68) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  4 )    // U5503,  4 | 6133 CARD1 CHANNL5 config_0
#define ex_6133_CARD1_6_0_R      ( _SN( 69) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  5 )    // U5503,  5 | 6133 CARD1 CHANNL6 config_0
#define ex_6133_CARD1_7_0_R      ( _SN( 70) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  6 )    // U5503,  6 | 6133 CARD1 CHANNL7 config_0

#define ex_6133_CARD1_1_1_R      ( _SN( 71) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  8 )    // U5503,  8 | 6133 CARD1 CHANNL1 config_1
#define ex_6133_CARD1_2_1_R      ( _SN( 72) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) |  9 )    // U5503,  9 | 6133 CARD1 CHANNL2 config_1
#define ex_6133_CARD1_3_1_R      ( _SN( 73) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) | 10 )    // U5503, 10 | 6133 CARD1 CHANNL3config_1
#define ex_6133_CARD1_4_1_R      ( _SN( 74) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) | 11 )    // U5503, 11 | 6133 CARD1 CHANNL4 config_1
#define ex_6133_CARD1_5_1_R      ( _SN( 75) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) | 12 )    // U5503, 12 | 6133 CARD1 CHANNL5 config_1
#define ex_6133_CARD1_6_1_R      ( _SN( 76) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) | 13 )    // U5503, 13 | 6133 CARD1 CHANNL6 config_1
#define ex_6133_CARD1_7_1_R      ( _SN( 77) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x26 << 7) | 14 )    // U5503, 14 | 6133 CARD1 CHANNL7 config_1

#define ex_CARD6_CH5_IN_0_R      ( _SN( 78) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x27 << 7) |  0 )    // U5510,  0 | 6133 CARD6 CHANNL5 _MUX2_config_0
#define ex_CARD6_CH2_IN_R        ( _SN( 79) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x27 << 7) |  1 )    // U5510,  1 | 6133 CARD6 CHANNL2 _MUX2_config

#define ex_CARD6_CH5_IN_1_R      ( _SN( 80) | IO_EXP_FLG | ex_O_0     | ( 1 << 21) | (2 << 18) | (0x27 << 7) |  8 )    // U5510,  8 | 6133 CARD6 CHANNL5 _MUX2_config_1

/**
 * U116, Slv_0x23, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  WL_RADIO_DISABLE#          OD       1        To disable WLAN's raido, low active
 * IO_01  BAT_LED#                   OD       1        Battery LED
 * IO_02  BT_RADIO_DISABLE#          OD       1        To disable Bluetooth radio, low active
 * IO_03  KBC_LOW_BAT#               OD       1        To notify APU, to enter low battary mode, low active
 * IO_04  TM2_B_WAKE                 O        0        EC to wake Blue Tooth module. HIGH active
 * IO_05  GNSS_RADIO_DISABLE#        OD       1        To disable WWAN's GNSS raido, low active
 * IO_06  MAIN_RADIO_DISABLE#        OD       1        To disable WWAN's radio, low active
 * IO_07  WWAN_CARD_POWER_OFF#       O        1        To control WWAN power on/off
 * IO_08  DEPOP_MUTE#                O        0        To mute codec POP noise
 * IO_09  DT#_M2SSD1_SW              OD       1        To switch between DT and M2 SSD1, LOW = DT, HIGH = M2SSD1
 * IO_10  PWRGRP_WALLE#_MP2_SEL      O        0        To control SPDT switch, low--WALLE, devices, high--APU MP2
 * IO_11  EVAL_EC_SMBUS1#_SW         OD       0        To switch between EC and APU SMBus1, LOW= SMBUS1, HIGH= EC
 * IO_12  WWAN#_X1_SW                OD       0        To switch between WWAN and X1 SLOT, LOW= WWAN, HIGH= X1 slot
 * IO_13  ODD#_M2SSD1_SW             OD       0        (Lilac Only) To switch between ODD and M2SSD1, LOW= ODD, HIGH= M2SSD1
 * IO_14  M2SSD1#_HDD_DT_SW          OD       0        Switching lanes between M2SSD1 and HDD (Lilac) or DT (Mayan), LOW = M2SSD1
 * IO_15  WWAN#_LOM_SW               OD       1        To switch between WWAN and LOM, LOW= WWAN, HIGH= LOM
 */
#define IOEXP_MASK_O___U116_I2C2_0x23              (0x00000590ul)  // 0000,0000,0000,0000,0000,0101,1001,0000
#define IOEXP_MASK_OD__U116_I2C2_0x23              (0x0000FA6Ful)  // 0000,0000,0000,0000,1111,1010,0110,1111
#define IOEXP_MASK_POR_U116_I2C2_0x23              (0x000082EFul)  // 0000,0000,0000,0000,1000,0010,1110,1111
#define IOEXP_I2C_PORT_U116_I2C2_0x23              (0x01)          //    Port: I2C_2
#define IOEXP_I2C_ADDR_U116_I2C2_0x23              (0x23)          // SlvAddr: (0x23 << 1), 8-bit: 0x46
#define IOEXP_I2C_SPED_U116_I2C2_0x23              (MD_I2C_EM_SPEED__CLK_100K)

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
#define IOEXP_MASK_O___U117_I2C2_0x21              (0x0000FC40ul)  // 0000,0000,0000,0000,1111,1100,0100,0000
#define IOEXP_MASK_OD__U117_I2C2_0x21              (0x0000033Ful)  // 0000,0000,0000,0000,0000,0011,0011,1111
#define IOEXP_MASK_POR_U117_I2C2_0x21              (0x0000233Ful)  // 0000,0000,0000,0000,0010,0011,0011,1111
#define IOEXP_I2C_PORT_U117_I2C2_0x21              (0x01)          //    Port: I2C_2
#define IOEXP_I2C_ADDR_U117_I2C2_0x21              (0x21)          // SlvAddr: (0x21 << 1), 8-bit: 0x42
#define IOEXP_I2C_SPED_U117_I2C2_0x21              (MD_I2C_EM_SPEED__CLK_100K)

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
 * IO_15  FCH_ODD_DA#                I        x        (Lilac/I) Notify EC that ODD device attention is assert, low active; (Mayan/O) MEMQ_SHOOTING_EC_APU
 */
#define IOEXP_MASK_O___U121_I2C0_0x20              (0x00000003ul)  // 0000,0000,0000,0000,0000,0000,0000,0011
#define IOEXP_MASK_OD__U121_I2C0_0x20              (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_MASK_POR_U121_I2C0_0x20              (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_I2C_PORT_U121_I2C0_0x20              (0x03)          //    Port: I2C_0
#define IOEXP_I2C_ADDR_U121_I2C0_0x20              (0x20)          // SlvAddr: (0x20 << 1), 8-bit: 0x40
#define IOEXP_I2C_SPED_U121_I2C0_0x20              (MD_I2C_EM_SPEED__CLK_100K)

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
#define IOEXP_MASK_O___U124_I2C2_0x22              (0x00000400ul)  // 0000,0000,0000,0000,0000,0100,0000,0000
#define IOEXP_MASK_OD__U124_I2C2_0x22              (0x0000FBEFul)  // 0000,0000,0000,0000,1111,1011,1110,1111
#define IOEXP_MASK_POR_U124_I2C2_0x22              (0x0000FFEFul)  // 0000,0000,0000,0000,1111,1111,1110,1111
#define IOEXP_I2C_PORT_U124_I2C2_0x22              (0x01)          //    Port: I2C_2
#define IOEXP_I2C_ADDR_U124_I2C2_0x22              (0x22)          // SlvAddr: (0x22 << 1), 8-bit: 0x44
#define IOEXP_I2C_SPED_U124_I2C2_0x22              (MD_I2C_EM_SPEED__CLK_100K)

/**
 * U5503, Slv_0x26, I2C_2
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
#define IOEXP_MASK_O___U5503_I2C2_0x26             (0x00007F7Ful)  // 0000,0000,0000,0000,0111,1111,0111,1111
#define IOEXP_MASK_OD__U5503_I2C2_0x26             (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_MASK_POR_U5503_I2C2_0x26             (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_I2C_PORT_U5503_I2C2_0x26             (0x01)          //    Port: I2C_2
#define IOEXP_I2C_ADDR_U5503_I2C2_0x26             (0x26)          // SlvAddr: (0x26 << 1), 8-bit: 0x4C
#define IOEXP_I2C_SPED_U5503_I2C2_0x26             (MD_I2C_EM_SPEED__CLK_100K)

/**
 * U5510, Slv_0x27, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  CARD6_CH5_IN_0_R           O        0        6133 CARD6 CHANNL5 _MUX2_config_0
 * IO_01  CARD6_CH2_IN_R             O        0        6133 CARD6 CHANNL2 _MUX2_config
 * IO_08  CARD6_CH5_IN_1_R           O        0        6133 CARD6 CHANNL5 _MUX2_config_1
 */
#define IOEXP_MASK_O___U5510_I2C2_0x27             (0x00000103ul)  // 0000,0000,0000,0000,0000,0001,0000,0011
#define IOEXP_MASK_OD__U5510_I2C2_0x27             (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_MASK_POR_U5510_I2C2_0x27             (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_I2C_PORT_U5510_I2C2_0x27             (0x01)          //    Port: I2C_2
#define IOEXP_I2C_ADDR_U5510_I2C2_0x27             (0x27)          // SlvAddr: (0x27 << 1), 8-bit: 0x4E
#define IOEXP_I2C_SPED_U5510_I2C2_0x27             (MD_I2C_EM_SPEED__CLK_100K)

#endif /*__BOARD_IOEXPTABLE_H__*/
