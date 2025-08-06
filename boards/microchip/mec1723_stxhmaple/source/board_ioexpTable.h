/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#ifndef __BOARD_IOEXPTABLE_H__
#define __BOARD_IOEXPTABLE_H__

#include "i2c_hub.h"

#define _SN(x)        (((x) & 0x7Ful) << 25)
#define PSN(p)        (((p) >> 25) & 0x7F)
#define ex_OD_1    ((1 << 16) | (3 << 5))  // [6:5]   2'b11 Open Drain
#define ex_OD_0    ((0 << 16) | (3 << 5))  // [16]    POR setting  (HIGH/LOW)
#define ex_O_1     ((1 << 16) | (2 << 5))  // [6:5]   2'b10 Output
#define ex_O_0     ((0 << 16) | (2 << 5))  // [16]    POR setting  (HIGH/LOW)
#define IO_EXP_FLG    (3ul << 14)            // 0 - Native; 2 - Null; 3 - IO_EXP
#define ex_IN_INTR              (1 << 5)   // [6:5]   2'b01 Input+INT_EN
#define ex_INPUT                (0 << 5)   // [6:5]   2'b00 Input

/*      ex NET NAME                    SEQ  |            | BUF_TYPE   |  I2C PORT  | I2C SPEED | SLAVE ADDR  | idx */
#define ex_AC_330W_PRSNT         ( _SN(  0) | IO_EXP_FLG | ex_INPUT   | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  0 )    // U147,  0 | Low when using 330W adaptor.
#define ex_DC_S5_ALW_EN_CTRL     ( _SN(  1) | IO_EXP_FLG | ex_INPUT   | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  1 )    // U147,  1 | High: ALW POWER ON IN DC MODE; Low: ALW POWER OFF IN DC MODE(default)
#define ex_FCHDEBUGBUS_EN        ( _SN(  2) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  2 )    // U147,  2 | Notify EC that FCH debug mode is enabled, high active
#define ex_DBG_CARD_PSNTn_3V3    ( _SN(  3) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  3 )    // U147,  3 | To notify EC, the FPGA debug card is present. low active
#define ex_LID_CLOSEDn           ( _SN(  4) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  4 )    // U147,  4 | Notify EC that Lid is closed, low active
#define ex_DOCK_INn              ( _SN(  5) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  5 )    // U147,  5 | Notify EC,dock is present, low active
#define ex_WWAN_RADIO_SWn        ( _SN(  6) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  6 )    // U147,  6 | Notify EC to toggle enable/disable WIFI radio, falling edge active
#define ex_WIFI_RADIO_SWn        ( _SN(  7) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  7 )    // U147,  7 | Notify EC to toggle enable/disable WIFI radio, falling edge active

#define ex_WLAN_IO33n_IO18_SEL   ( _SN(  8) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  8 )    // U147,  8 | Notify EC the M.2 WLAN card I/O level. Low --3.3V level, High -- 1.8V level
#define ex_EXT_TALERTn           ( _SN(  9) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) |  9 )    // U147,  9 | To nofity EC, an overheating event is occurred. low active
#define ex_DIGIT_DISP_SW         ( _SN( 10) | IO_EXP_FLG | ex_IN_INTR | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) | 10 )    // U147, 10 | Notify EC to toggle debug post code or Board basic info, falling edge active
#define ex_CHG_PROCHOTn2         ( _SN( 11) | IO_EXP_FLG | ex_INPUT   | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) | 13 )    // U147, 13 | Notify EC that charger2 is overheating, low active
#define ex_CHG_PROCHOTn1         ( _SN( 12) | IO_EXP_FLG | ex_INPUT   | (I2C_0 << 21) | (2 << 18) | (0x27 << 7) | 14 )    // U147, 14 | Notify EC that charger1 is overheating, low active

#define ex_TPM_S0I3n             ( _SN( 13) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  0 )    // U141,  0 | EC to drive this signal low in S0i3 state
#define ex_TPM_PWR_EN            ( _SN( 14) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  1 )    // U141,  1 | EC to enable TPM power, high active
#define ex_M2_SSD1_PWREN         ( _SN( 15) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  2 )    // U141,  2 | EC to enable M.2 SSD0 power, high active
#define ex_DP0_HPD               ( _SN( 16) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  3 )    // U141,  3 | EC to drive this signal High/Low to mimic Plug-in/ Plug-out
#define ex_DP1_HPD               ( _SN( 17) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  4 )    // U141,  4 | EC to drive this signal High/Low to mimic Plug-in/ Plug-out
#define ex_WWAN_MODULE_RSTn      ( _SN( 18) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  5 )    // U141,  5 | To reset WWAN module, high active
#define ex_CARD7_CH5_IN_1_R      ( _SN( 19) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  6 )    // U141,  6 | 'DAP USE ONLY ' CARD7_CH5' MUX CONTROL
#define ex_CARD7_CH5_IN_0_R      ( _SN( 20) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  7 )    // U141,  7 | 'DAP USE ONLY ' CARD7_CH5' MUX CONTROL

#define ex_SMBUS0_BUFF_EN        ( _SN( 21) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  8 )    // U141,  8 | EC to enable SMBus0 buffer, high active
#define ex_SMBUS1_BUFF_EN        ( _SN( 22) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) |  9 )    // U141,  9 | EC to enable SMBus1 buffer, high active
#define ex_MUX0_S1               ( _SN( 23) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) | 10 )    // U141, 10 | To control 4:1 I2C MUX0 routing, combine with MUX0_S0
#define ex_MUX0_S0               ( _SN( 24) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) | 11 )    // U141, 11 | To control 4:1 I2C MUX0 routing, combine with MUX0_S1
#define ex_MUX1_S1               ( _SN( 25) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) | 12 )    // U141, 12 | To control 4:1 I2C MUX1 routing, combine with MUX1_S0
#define ex_MUX1_S0               ( _SN( 26) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) | 13 )    // U141, 13 | To control 4:1 I2C MUX1 routing, combine with MUX1_S1
#define ex_MUX2_S1               ( _SN( 27) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) | 14 )    // U141, 14 | To control 4:1 I2C MUX2 routing, combine with MUX2_S0
#define ex_MUX2_S0               ( _SN( 28) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x21 << 7) | 15 )    // U141, 15 | To control 4:1 I2C MUX2 routing, combine with MUX2_S1

#define ex_TPAD_DISABLEn         ( _SN( 29) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  0 )    // U148,  0 | To disable touch pad, low active
#define ex_FPR_LOCKn             ( _SN( 30) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  1 )    // U148,  1 | When active, Finger print enters low power state, should be High for normal operation
#define ex_FPR_OFFn              ( _SN( 31) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  2 )    // U148,  2 | High to enable wake up function, low to disable wake up function
#define ex_FPR_PWREN             ( _SN( 32) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  3 )    // U148,  3 | EC to enable Fingerprint power, high active
#define ex_FPR_RSVD              ( _SN( 33) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  4 )    // U148,  4 | Reserved for Fingerprint side band control
#define ex_USBC_DBG0_EN          ( _SN( 34) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  5 )    // U148,  5 | EC to enable switch for usbc0 sbu bypass, high active.
#define ex_TPNL_EN               ( _SN( 35) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  6 )    // U148,  6 | EC to enable Touch panel function, high active
#define ex_TPNL_PWR_EN           ( _SN( 36) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  7 )    // U148,  7 | EC to enable Touch panel power, high active

#define ex_USB5_MUX_BTn_TPNL_SEL ( _SN( 37) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  8 )    // U148,  8 | EC to select USB5 routing, low-BT, high--TPNL
#define ex_USB6_MUX_FPRn_GBE_SEL ( _SN( 38) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) |  9 )    // U148,  9 | EC to select USB6 routing, low-Fingerprint, high--GbE
#define ex_USB_CAM_PWREN         ( _SN( 39) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) | 10 )    // U148, 10 | EC to enable USB CAM power, high active
#define ex_WWAN_PWREN            ( _SN( 40) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) | 11 )    // U148, 11 | EC to enable WWAN power, high active
#define ex_WLAN_PWREN            ( _SN( 41) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) | 12 )    // U148, 12 | EC to enable WLAN power, high active
#define ex_SD_PWREN              ( _SN( 42) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) | 13 )    // U148, 13 | EC to enable SD controller power, high active
#define ex_M2_SSD0_PWREN         ( _SN( 43) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) | 14 )    // U148, 14 | EC to enable M.2 SSD0 power, high active
#define ex_LOM_PWREN             ( _SN( 44) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x22 << 7) | 15 )    // U148, 15 | EC to enable LOM power, high active

#define ex_WL_RADIO_DISABLE      ( _SN( 45) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  0 )    // U140,  0 | To disable WLAN's raido, high active
#define ex_BAT_LEDn              ( _SN( 46) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  1 )    // U140,  1 | Battery LED
#define ex_BT_RADIO_DISABLE      ( _SN( 47) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  2 )    // U140,  2 | To disable Bluetooth radio, high active
#define ex_KBC_LOW_BATn          ( _SN( 48) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  3 )    // U140,  3 | To notify APU, to enter low battary mode, low active
#define ex_M2_BT_WAKE            ( _SN( 49) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  4 )    // U140,  4 | EC to wake Blue Tooth module. HIGH active
#define ex_GNSS_RADIO_DISABLEn   ( _SN( 50) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  5 )    // U140,  5 | To disable WWAN's GNSS raido, low active
#define ex_MAIN_RADIO_DISABLEn   ( _SN( 51) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  6 )    // U140,  6 | To disable WWAN's radio, low active
#define ex_WWAN_CARD_POWER_OFFn  ( _SN( 52) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  7 )    // U140,  7 | To control WWAN power on/off

#define ex_DEPOP_MUTEn           ( _SN( 53) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  8 )    // U140,  8 | To mute codec POP noise
#define ex_SMBUS1_RT_BUFF_EN     ( _SN( 54) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) |  9 )    // U140,  9 | To I2C0/SMBUS1 buffer. Default = 0; Re-timer FW Update = 1.
#define ex_PWRGRP_WALLEn_MP2_SEL ( _SN( 55) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) | 10 )    // U140, 10 | To control SPDT switch, low--WALLE, devices, high--APU MP2
#define ex_PROCHOTn_BPMODE_EN    ( _SN( 56) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) | 12 )    // U140, 12 | PROCHOT# bypass mode enable
#define ex_ADAPTER_OFF           ( _SN( 57) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) | 13 )    // U140, 13 | To gate adapter power source, high active
#define ex_AC_SINK_OFF           ( _SN( 58) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) | 14 )    // U140, 14 | To gate AC adapter power source, high active
#define ex_PD_SINK_OFF           ( _SN( 59) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x25 << 7) | 15 )    // U140, 15 | To gate PD adapter power source, high active

#define ex_WWAN_LANE0n_WLAN_LANE1_SW ( _SN( 60) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  0 )    // U98,  0 | WWAN PCIe x1 / x2 mode control. Refer to 
#define ex_WLAN_LANE0n_WWAN_LANE1_SW ( _SN( 61) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  1 )    // U98,  1 | WLAN PCIe x1 / x2 mode control. Refer to 
#define ex_EC_WLAN_WIFI_RST      ( _SN( 62) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  2 )    // U98,  2 | To reset WLAN module, high active
#define ex_TPAD_FW_SEC           ( _SN( 63) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  3 )    // U98,  3 | for reprogramming the FW image on the touchpad,default low, high active
#define ex_I2C_MUX_OEn           ( _SN( 64) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  4 )    // U98,  4 | EC control to gate I2C MUX chip output enable, low to enable output; Drive I2C_MUX_OE# to low when APU_SYS_PWRGD is asserted
#define ex_GBE_S0_PWR_EN         ( _SN( 65) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  5 )    // U98,  5 | EC to control GbE S0 domain power enable
#define ex_SD_MAIN_PWR_EN        ( _SN( 66) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  6 )    // U98,  6 | EC to control SD S0 domain power enable
#define ex_CAM_FW_UPDATE_WPn     ( _SN( 67) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  7 )    // U98,  7 | Camera FW update write protect. Low active, low for normal operation

#define ex_EDP_SMUX_PWM_EN       ( _SN( 68) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  8 )    // U98,  8 | Smart MUX PWM control
#define ex_EDP_SMUX_BL_ON        ( _SN( 69) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) |  9 )    // U98,  9 | Smart MUX back light on
#define ex_EDP_SMUX_PNL_RSTn     ( _SN( 70) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) | 10 )    // U98, 10 | Smart MUX panel reset
#define ex_EDP_SMUX_PWM_MUX_SEL  ( _SN( 71) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) | 11 )    // U98, 11 | Smart MUX PWM mux control
#define ex_WWAN_WLAN_PE_MUX_PD   ( _SN( 72) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) | 12 )    // U98, 12 | WWAN/WLAN PCIe mux power down
#define ex_NFC_I2C_BUFF_EN       ( _SN( 73) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) | 13 )    // U98, 13 | EC to control NFC I2C buffer enable, high active
#define ex_UART0_WLANn_HDR_SEL   ( _SN( 74) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x26 << 7) | 14 )    // U98, 14 | UART0 MUX control. High-UART HDR [Default]; Low-WLAN

#define ex_APU_VDDCORE_LED_ON_EC ( _SN( 75) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  0 )    // U38,  0 | Reserved for Vcore LED
#define ex_APU_VDDCORE_HIGH_EC   ( _SN( 76) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  1 )    // U38,  1 | Reserved for Vcore LED
#define ex_DT_PWREN              ( _SN( 77) | IO_EXP_FLG | ex_OD_0    | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  2 )    // U38,  2 | EC to enable DT slot power, high active
#define ex_MAPLE_TVn_UU          ( _SN( 78) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  3 )    // U38,  3 | Maple only. TV PCBA = 0; UU PCBA =1
#define ex_TBT_FORCE_PWRON       ( _SN( 79) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  4 )    // U38,  4 | Reserved for Turner Card.
#define ex_TBT_RTD3_PWR_EN       ( _SN( 80) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  5 )    // U38,  5 | Reserved for Turner Card.
#define ex_TURNER_GPIO1_RSVD     ( _SN( 81) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  6 )    // U38,  6 | Reserved for Turner Card.
#define ex_EC_MIPI_S0_GPIO       ( _SN( 82) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  7 )    // U38,  7 | Reserved for MIPI CAM.

#define ex_TPAD_I2C_BUFF_EN      ( _SN( 83) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  8 )    // U38,  8 | EC to control TPAD I2C buffer enable, high active
#define ex_TPNL_I2C_BUFF_EN      ( _SN( 84) | IO_EXP_FLG | ex_OD_1    | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) |  9 )    // U38,  9 | EC to control TPNL I2C buffer enable, high active
#define ex_I2C_LLT_GATEn         ( _SN( 85) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) | 10 )    // U38, 10 | EC control to gate SFH 3V3 route path, low active
#define ex_USBC1_DBG_EC_EN       ( _SN( 86) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) | 11 )    // U38, 11 | EC to enable switch for usbc1 sbu bypass, high active.
#define ex_ESP32_SW3_R           ( _SN( 87) | IO_EXP_FLG | ex_INPUT   | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) | 12 )    // U38, 12 | reserved GPIO to ESP32
#define ex_USBA_PWR_EN           ( _SN( 88) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) | 13 )    // U38, 13 | Load Switch EN for all USBA port
#define ex_3_3V_SENSE_EN         ( _SN( 89) | IO_EXP_FLG | ex_O_0     | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) | 14 )    // U38, 14 | 3.3V_SENSE_enable, NC reserved
#define ex_EC_IOEXP_APU_PCC_L    ( _SN( 90) | IO_EXP_FLG | ex_O_1     | (I2C_2 << 21) | (2 << 18) | (0x23 << 7) | 15 )    // U38, 15 | RSVD for APU PCC function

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
 * IO_09  SMBUS1_RT_BUFF_EN          O        0        To I2C0/SMBUS1 buffer. Default = 0; Re-timer FW Update = 1.
 * IO_10  PWRGRP_WALLE#_MP2_SEL      O        0        To control SPDT switch, low--WALLE, devices, high--APU MP2
 * IO_12  PROCHOT#_BPMODE_EN         O        1        PROCHOT# bypass mode enable
 * IO_13  ADAPTER_OFF                O        0        To gate adapter power source, high active
 * IO_14  AC_SINK_OFF                O        0        To gate AC adapter power source, high active
 * IO_15  PD_SINK_OFF                O        0        To gate PD adapter power source, high active
 */
#define IOEXP_MASK_O___U140_I2C2_0x25              (0x0000F79Dul)  // 0000,0000,0000,0000,1111,0111,1001,1101
#define IOEXP_MASK_OD__U140_I2C2_0x25              (0x00000062ul)  // 0000,0000,0000,0000,0000,0000,0110,0010
#define IOEXP_MASK_POR_U140_I2C2_0x25              (0x0000106Aul)  // 0000,0000,0000,0000,0001,0000,0110,1010
#define IOEXP_I2C_PORT_U140_I2C2_0x25              (I2C_2)         //    Port: I2C_2
#define IOEXP_I2C_ADDR_U140_I2C2_0x25              (0x25)          // SlvAddr: (0x25 << 1), 8-bit: 0x4A

/*
 * U141, Slv_0x21, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  TPM_S0I3#                  OD       1        EC to drive this signal low in S0i3 state
 * IO_01  TPM_PWR_EN                 OD       0        EC to enable TPM power, high active
 * IO_02  M2_SSD1_PWREN              OD       0        EC to enable M.2 SSD0 power, high active
 * IO_03  DP0_HPD                    OD       1        EC to drive this signal High/Low to mimic Plug-in/ Plug-out
 * IO_04  DP1_HPD                    OD       1        EC to drive this signal High/Low to mimic Plug-in/ Plug-out
 * IO_05  WWAN_MODULE_RST#           OD       1        To reset WWAN module, high active
 * IO_06  CARD7_CH5_IN_1_R           O        0        'DAP USE ONLY ' CARD7_CH5' MUX CONTROL
 * IO_07  CARD7_CH5_IN_0_R           O        0        'DAP USE ONLY ' CARD7_CH5' MUX CONTROL
 * IO_08  SMBUS0_BUFF_EN             OD       1        EC to enable SMBus0 buffer, high active
 * IO_09  SMBUS1_BUFF_EN             OD       1        EC to enable SMBus1 buffer, high active
 * IO_10  MUX0_S1                    O        0        To control 4:1 I2C MUX0 routing, combine with MUX0_S0
 * IO_11  MUX0_S0                    O        0        To control 4:1 I2C MUX0 routing, combine with MUX0_S1
 * IO_12  MUX1_S1                    O        0        To control 4:1 I2C MUX1 routing, combine with MUX1_S0
 * IO_13  MUX1_S0                    O        1        To control 4:1 I2C MUX1 routing, combine with MUX1_S1
 * IO_14  MUX2_S1                    O        0        To control 4:1 I2C MUX2 routing, combine with MUX2_S0
 * IO_15  MUX2_S0                    O        0        To control 4:1 I2C MUX2 routing, combine with MUX2_S1
 */
#define IOEXP_MASK_O___U141_I2C2_0x21              (0x0000FCC0ul)  // 0000,0000,0000,0000,1111,1100,1100,0000
#define IOEXP_MASK_OD__U141_I2C2_0x21              (0x0000033Ful)  // 0000,0000,0000,0000,0000,0011,0011,1111
#define IOEXP_MASK_POR_U141_I2C2_0x21              (0x00002339ul)  // 0000,0000,0000,0000,0010,0011,0011,1001
#define IOEXP_I2C_PORT_U141_I2C2_0x21              (I2C_2)         //    Port: I2C_2
#define IOEXP_I2C_ADDR_U141_I2C2_0x21              (0x21)          // SlvAddr: (0x21 << 1), 8-bit: 0x42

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
 * IO_13  CHG_PROCHOT#2              I        x        Notify EC that charger2 is overheating, low active
 * IO_14  CHG_PROCHOT#1              I        x        Notify EC that charger1 is overheating, low active
 */
#define IOEXP_MASK_O___U147_I2C0_0x27              (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_MASK_OD__U147_I2C0_0x27              (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_MASK_POR_U147_I2C0_0x27              (0x00000000ul)  // 0000,0000,0000,0000,0000,0000,0000,0000
#define IOEXP_I2C_PORT_U147_I2C0_0x27              (I2C_0)         //    Port: I2C_0
#define IOEXP_I2C_ADDR_U147_I2C0_0x27              (0x27)          // SlvAddr: (0x27 << 1), 8-bit: 0x4E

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
 * IO_08  USB5_MUX_BT#_TPNL_SEL      O        0        EC to select USB5 routing, low-BT, high--TPNL
 * IO_09  USB6_MUX_FPR#_GBE_SEL      O        1        EC to select USB6 routing, low-Fingerprint, high--GbE
 * IO_10  USB_CAM_PWREN              O        0        EC to enable USB CAM power, high active
 * IO_11  WWAN_PWREN                 OD       0        EC to enable WWAN power, high active
 * IO_12  WLAN_PWREN                 OD       0        EC to enable WLAN power, high active
 * IO_13  SD_PWREN                   OD       0        EC to enable SD controller power, high active
 * IO_14  M2_SSD0_PWREN              OD       0        EC to enable M.2 SSD0 power, high active
 * IO_15  LOM_PWREN                  OD       0        EC to enable LOM power, high active
 */
#define IOEXP_MASK_O___U148_I2C2_0x22              (0x00000726ul)  // 0000,0000,0000,0000,0000,0111,0010,0110
#define IOEXP_MASK_OD__U148_I2C2_0x22              (0x0000F8C9ul)  // 0000,0000,0000,0000,1111,1000,1100,1001
#define IOEXP_MASK_POR_U148_I2C2_0x22              (0x00000207ul)  // 0000,0000,0000,0000,0000,0010,0000,0111
#define IOEXP_I2C_PORT_U148_I2C2_0x22              (I2C_2)         //    Port: I2C_2
#define IOEXP_I2C_ADDR_U148_I2C2_0x22              (0x22)          // SlvAddr: (0x22 << 1), 8-bit: 0x44

/*
 * U38, Slv_0x23, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  APU_VDDCORE_LED_ON_EC      I        x        Reserved for Vcore LED
 * IO_01  APU_VDDCORE_HIGH_EC        I        x        Reserved for Vcore LED
 * IO_02  DT_PWREN                   OD       0        EC to enable DT slot power, high active
 * IO_03  MAPLE_TV#_UU               O        0        Maple only. TV PCBA = 0; UU PCBA =1
 * IO_04  TBT_FORCE_PWRON            I        x        Reserved for Turner Card.
 * IO_05  TBT_RTD3_PWR_EN            I        x        Reserved for Turner Card.
 * IO_06  TURNER_GPIO1_RSVD          I        x        Reserved for Turner Card.
 * IO_07  EC_MIPI_S0_GPIO            I        x        Reserved for MIPI CAM.
 * IO_08  TPAD_I2C_BUFF_EN           OD       1        EC to control TPAD I2C buffer enable, high active
 * IO_09  TPNL_I2C_BUFF_EN           OD       1        EC to control TPNL I2C buffer enable, high active
 * IO_10  I2C_LLT_GATE#              O        1        EC control to gate SFH 3V3 route path, low active
 * IO_11  USBC1_DBG_EC_EN            O        0        EC to enable switch for usbc1 sbu bypass, high active.
 * IO_12  ESP32_SW3_R                I        x        reserved GPIO to ESP32
 * IO_13  USBA_PWR_EN                O        1        Load Switch EN for all USBA port
 * IO_14  3.3V_SENSE_EN              O        0        3.3V_SENSE_enable, NC reserved
 * IO_15  EC_IOEXP_APU_PCC_L         O        1        RSVD for APU PCC function
 */
#define IOEXP_MASK_O___U38_I2C2_0x23               (0x0000EC08ul)  // 0000,0000,0000,0000,1110,1100,0000,1000
#define IOEXP_MASK_OD__U38_I2C2_0x23               (0x00000304ul)  // 0000,0000,0000,0000,0000,0011,0000,0100
#define IOEXP_MASK_POR_U38_I2C2_0x23               (0x0000A700ul)  // 0000,0000,0000,0000,1010,0111,0000,0000
#define IOEXP_I2C_PORT_U38_I2C2_0x23               (I2C_2)         //    Port: I2C_2
#define IOEXP_I2C_ADDR_U38_I2C2_0x23               (0x23)          // SlvAddr: (0x23 << 1), 8-bit: 0x46

/*
 * U98, Slv_0x26, I2C_2
 *
 *        NetName                    BufType  POR_Def  Comment
 * IO_00  WWAN_LANE0#_WLAN_LANE1_SW  OD       0        WWAN PCIe x1 / x2 mode control. Refer to 
 * IO_01  WLAN_LANE0#_WWAN_LANE1_SW  OD       0        WLAN PCIe x1 / x2 mode control. Refer to 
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
 * IO_12  WWAN_WLAN_PE_MUX_PD        O        1        WWAN/WLAN PCIe mux power down
 * IO_13  NFC_I2C_BUFF_EN            OD       1        EC to control NFC I2C buffer enable, high active
 * IO_14  UART0_WLAN#_HDR_SEL        OD       1        UART0 MUX control. High-UART HDR [Default]; Low-WLAN
 */
#define IOEXP_MASK_O___U98_I2C2_0x26               (0x00001F8Cul)  // 0000,0000,0000,0000,0001,1111,1000,1100
#define IOEXP_MASK_OD__U98_I2C2_0x26               (0x00006073ul)  // 0000,0000,0000,0000,0110,0000,0111,0011
#define IOEXP_MASK_POR_U98_I2C2_0x26               (0x00007010ul)  // 0000,0000,0000,0000,0111,0000,0001,0000
#define IOEXP_I2C_PORT_U98_I2C2_0x26               (I2C_2)         //    Port: I2C_2
#define IOEXP_I2C_ADDR_U98_I2C2_0x26               (0x26)          // SlvAddr: (0x26 << 1), 8-bit: 0x4C


#endif // end of __BOARD_IOEXPTABLE_H__
