/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "board_vrCfg.h"
#include <board_id.h>
#include <logging/log.h>
#include <assert.h>
#include "postcode_led_hub.h"
#include "board_config.h"
LOG_MODULE_REGISTER(vrcfg, CONFIG_VR_CONFIG_LOG_LEVEL);
K_TIMER_DEFINE(vrReadyTimer,NULL,NULL);

#define BOARD_VR_DUMP_ENABLE      (0)

static bool _s_isInVrLowPowerMode = false;

DEV_SVI3_CPMPRESSED g_svi3VrCfg[] = {

  { .reg = 0x00, .table = 0x004, .page = 0x1, .val =   0x00 },    // T 0000,0000,0100, P 0001, PAGE
  { .reg = 0x00, .table = 0x004, .page = 0x2, .val =   0x01 },    // T 0000,0000,0100, P 0010, ...
  { .reg = 0x00, .table = 0x004, .page = 0x4, .val =   0x02 },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x01, .table = 0x007, .page = 0x7, .val =   0x80 },    // T 0000,0000,0111, P 0111, OPERATION
  { .reg = 0x21, .table = 0x007, .page = 0x7, .val = 0x00C8 },    // T 0000,0000,0111, P 0111, VOUT_COMMAND
  { .reg = 0x22, .table = 0x007, .page = 0x7, .val = 0x0000 },    // T 0000,0000,0111, P 0111, MFR_VOUT_TRIM
  { .reg = 0x24, .table = 0x007, .page = 0x7, .val = 0x004E },    // T 0000,0000,0111, P 0111, VOUT_MAX
  { .reg = 0x2B, .table = 0x007, .page = 0x7, .val = 0x0000 },    // T 0000,0000,0111, P 0111, VOUT_MIN
  { .reg = 0x35, .table = 0x007, .page = 0x1, .val = 0x0026 },    // T 0000,0000,0111, P 0001, VIN_ON
  { .reg = 0x36, .table = 0x007, .page = 0x1, .val = 0x0022 },    // T 0000,0000,0111, P 0001, VIN_OFF
  { .reg = 0x38, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, MFR_CUR_GAIN_OFFSET_PH1
  { .reg = 0x38, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x39, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, MFR_CUR_GAIN_OFFSET_PH2
  { .reg = 0x39, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x3A, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, MFR_CUR_GAIN_OFFSET_PH3
  { .reg = 0x3A, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x3B, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, MFR_CUR_GAIN_OFFSET_PH4
  { .reg = 0x3B, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x3C, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, MFR_CUR_GAIN_OFFSET_PH5
  { .reg = 0x3C, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x3D, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, MFR_CUR_GAIN_OFFSET_PH6
  { .reg = 0x3D, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x3E, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, MFR_CUR_GAIN_OFFSET_PH7
  { .reg = 0x3E, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x3F, .table = 0x001, .page = 0x1, .val = 0x7CA5 },    // T 0000,0000,0001, P 0001, MFR_CUR_GAIN_OFFSET_PH8
  { .reg = 0x3F, .table = 0x006, .page = 0x1, .val = 0xF753 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x40, .table = 0x006, .page = 0x3, .val = 0x026B },    // T 0000,0000,0110, P 0011, MFR_SLOPE_SET_1PHS
  { .reg = 0x40, .table = 0x001, .page = 0x3, .val = 0x056C },    // T 0000,0000,0001, P 0011, ...
  { .reg = 0x40, .table = 0x004, .page = 0x4, .val = 0x0246 },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x40, .table = 0x002, .page = 0x4, .val = 0x0341 },    // T 0000,0000,0010, P 0100, ...
  { .reg = 0x40, .table = 0x001, .page = 0x4, .val = 0x0651 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x41, .table = 0x001, .page = 0x3, .val = 0x0A36 },    // T 0000,0000,0001, P 0011, MFR_SLOPE_SET_2PHS
  { .reg = 0x41, .table = 0x006, .page = 0x3, .val = 0x0534 },    // T 0000,0000,0110, P 0011, ...
  { .reg = 0x41, .table = 0x001, .page = 0x4, .val = 0x0A29 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x41, .table = 0x006, .page = 0x4, .val = 0x0A27 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x42, .table = 0x006, .page = 0x1, .val = 0x0822 },    // T 0000,0000,0110, P 0001, MFR_SLOPE_SET_3PHS
  { .reg = 0x42, .table = 0x006, .page = 0x2, .val = 0x0F22 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x42, .table = 0x001, .page = 0x3, .val = 0x0F24 },    // T 0000,0000,0001, P 0011, ...
  { .reg = 0x43, .table = 0x006, .page = 0x1, .val = 0x4B19 },    // T 0000,0000,0110, P 0001, MFR_SLOPE_SET_4PHS
  { .reg = 0x43, .table = 0x001, .page = 0x1, .val = 0x141B },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x44, .table = 0x006, .page = 0x1, .val = 0x1914 },    // T 0000,0000,0110, P 0001, MFR_SLOPE_SET_5PHS
  { .reg = 0x44, .table = 0x001, .page = 0x1, .val = 0x1916 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x45, .table = 0x006, .page = 0x1, .val = 0x1E10 },    // T 0000,0000,0110, P 0001, MFR_SLOPE_SET_6PHS
  { .reg = 0x45, .table = 0x001, .page = 0x1, .val = 0x1E12 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x46, .table = 0x001, .page = 0x1, .val = 0x2310 },    // T 0000,0000,0001, P 0001, MFR_SLOPE_SET_7PHS
  { .reg = 0x46, .table = 0x006, .page = 0x1, .val = 0x230E },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x47, .table = 0x006, .page = 0x1, .val = 0x280C },    // T 0000,0000,0110, P 0001, MFR_SLOPE_SET_8PHS
  { .reg = 0x47, .table = 0x001, .page = 0x1, .val = 0x280E },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x48, .table = 0x001, .page = 0x1, .val = 0x056C },    // T 0000,0000,0001, P 0001, MFR_SLOPE_SET_DCM
  { .reg = 0x48, .table = 0x006, .page = 0x1, .val = 0x025B },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x48, .table = 0x004, .page = 0x2, .val = 0x0254 },    // T 0000,0000,0100, P 0010, ...
  { .reg = 0x48, .table = 0x002, .page = 0x2, .val = 0x025A },    // T 0000,0000,0010, P 0010, ...
  { .reg = 0x48, .table = 0x001, .page = 0x2, .val = 0x055A },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x48, .table = 0x001, .page = 0x4, .val = 0x064B },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x48, .table = 0x002, .page = 0x4, .val = 0x033C },    // T 0000,0000,0010, P 0100, ...
  { .reg = 0x48, .table = 0x004, .page = 0x4, .val = 0x0246 },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x49, .table = 0x007, .page = 0x1, .val = 0x0000 },    // T 0000,0000,0111, P 0001, MFR_SLOPE_SET_EXT
  { .reg = 0x49, .table = 0x006, .page = 0x2, .val = 0x2000 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x49, .table = 0x001, .page = 0x6, .val = 0x1000 },    // T 0000,0000,0001, P 0110, ...
  { .reg = 0x49, .table = 0x006, .page = 0x4, .val = 0x1000 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x4A, .table = 0x001, .page = 0x1, .val = 0x0040 },    // T 0000,0000,0001, P 0001, MFR_SLOPE_SET_EXT_DCM
  { .reg = 0x4A, .table = 0x006, .page = 0x1, .val = 0x0080 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x54, .table = 0x004, .page = 0x1, .val = 0x029D },    // T 0000,0000,0100, P 0001, OCP_UCP_SET
  { .reg = 0x54, .table = 0x001, .page = 0x1, .val = 0x014F },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x54, .table = 0x002, .page = 0x1, .val = 0x029E },    // T 0000,0000,0010, P 0001, ...
  { .reg = 0x54, .table = 0x006, .page = 0x2, .val = 0x029B },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x54, .table = 0x001, .page = 0x2, .val = 0x014D },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x54, .table = 0x006, .page = 0x4, .val = 0x0288 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x54, .table = 0x001, .page = 0x4, .val = 0x0145 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x55, .table = 0x007, .page = 0x1, .val = 0xB024 },    // T 0000,0000,0111, P 0001, VIN_OV_UV_SET
  { .reg = 0x56, .table = 0x004, .page = 0x1, .val = 0x06C3 },    // T 0000,0000,0100, P 0001, IOUT_CAL_OFFSET_GAIN
  { .reg = 0x56, .table = 0x001, .page = 0x1, .val = 0x2AB9 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x56, .table = 0x002, .page = 0x1, .val = 0x02CD },    // T 0000,0000,0010, P 0001, ...
  { .reg = 0x56, .table = 0x004, .page = 0x2, .val = 0x00CD },    // T 0000,0000,0100, P 0010, ...
  { .reg = 0x56, .table = 0x002, .page = 0x2, .val = 0x14CD },    // T 0000,0000,0010, P 0010, ...
  { .reg = 0x56, .table = 0x001, .page = 0x2, .val = 0x7EB4 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x56, .table = 0x004, .page = 0x4, .val = 0x0ADC },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x56, .table = 0x001, .page = 0x4, .val = 0x5ABE },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x56, .table = 0x002, .page = 0x4, .val = 0x28AA },    // T 0000,0000,0010, P 0100, ...
  { .reg = 0x57, .table = 0x007, .page = 0x1, .val = 0xB50A },    // T 0000,0000,0111, P 0001, MFR_CB_SATU_PI
  { .reg = 0x57, .table = 0x007, .page = 0x6, .val = 0x000A },    // T 0000,0000,0111, P 0110, ...
  { .reg = 0x58, .table = 0x007, .page = 0x7, .val = 0x0520 },    // T 0000,0000,0111, P 0111, MFR_VCAL_PI
  { .reg = 0x59, .table = 0x007, .page = 0x7, .val = 0x8000 },    // T 0000,0000,0111, P 0111, OCP_CAL_GAIN_OFFSET
  { .reg = 0x5A, .table = 0x007, .page = 0x1, .val = 0x0000 },    // T 0000,0000,0111, P 0001, MFR_CS_OFFSET32
  { .reg = 0x5B, .table = 0x007, .page = 0x1, .val = 0x0000 },    // T 0000,0000,0111, P 0001, MFR_CS_OFFSET54
  { .reg = 0x5C, .table = 0x006, .page = 0x2, .val = 0x0001 },    // T 0000,0000,0110, P 0010, MFR_CS_OFFSET76
  { .reg = 0x5C, .table = 0x002, .page = 0x4, .val = 0x8086 },    // T 0000,0000,0010, P 0100, ...
  { .reg = 0x5C, .table = 0x001, .page = 0x7, .val = 0x0000 },    // T 0000,0000,0001, P 0111, ...
  { .reg = 0x5C, .table = 0x006, .page = 0x1, .val = 0x0000 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x5C, .table = 0x004, .page = 0x4, .val = 0x0000 },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x5D, .table = 0x006, .page = 0x1, .val = 0xFF00 },    // T 0000,0000,0110, P 0001, MFR_CS_OFFSET8_CS_RES
  { .reg = 0x5D, .table = 0x001, .page = 0x1, .val = 0x3000 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x5D, .table = 0x006, .page = 0x2, .val = 0x00AA },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x5D, .table = 0x001, .page = 0x2, .val = 0x00AF },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x5D, .table = 0x001, .page = 0x4, .val = 0xB215 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x5D, .table = 0x002, .page = 0x4, .val = 0x8300 },    // T 0000,0000,0010, P 0100, ...
  { .reg = 0x5D, .table = 0x004, .page = 0x4, .val = 0x0000 },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x5E, .table = 0x007, .page = 0x7, .val = 0x3214 },    // T 0000,0000,0111, P 0111, MFR_TEMP_GAIN_OFFSET
  { .reg = 0x5F, .table = 0x001, .page = 0x1, .val = 0xA8E0 },    // T 0000,0000,0001, P 0001, MFR_RAIL_CTRL1
  { .reg = 0x5F, .table = 0x001, .page = 0x2, .val = 0xE8E0 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x5F, .table = 0x002, .page = 0x3, .val = 0xBCF0 },    // T 0000,0000,0010, P 0011, ...
  { .reg = 0x5F, .table = 0x001, .page = 0x4, .val = 0xE860 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x5F, .table = 0x006, .page = 0x4, .val = 0xBCE0 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x5F, .table = 0x004, .page = 0x3, .val = 0xBCE0 },    // T 0000,0000,0100, P 0011, ...
  { .reg = 0x60, .table = 0x007, .page = 0x7, .val = 0x1C01 },    // T 0000,0000,0111, P 0111, MFR_RAIL_CTRL2
  { .reg = 0x61, .table = 0x001, .page = 0x1, .val = 0x0007 },    // T 0000,0000,0001, P 0001, MFR_VR_BOOT
  { .reg = 0x61, .table = 0x006, .page = 0x1, .val = 0x0067 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x61, .table = 0x006, .page = 0x6, .val = 0x0066 },    // T 0000,0000,0110, P 0110, ...
  { .reg = 0x61, .table = 0x001, .page = 0x6, .val = 0x0006 },    // T 0000,0000,0001, P 0110, ...
  { .reg = 0x62, .table = 0x001, .page = 0x1, .val = 0xF320 },    // T 0000,0000,0001, P 0001, MFR_FAST_ADC_ADDR
  { .reg = 0x62, .table = 0x006, .page = 0x1, .val = 0xE320 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x63, .table = 0x002, .page = 0x2, .val = 0x00B6 },    // T 0000,0000,0010, P 0010, MFR_SW_PRD_SET
  { .reg = 0x63, .table = 0x005, .page = 0x3, .val = 0x00A7 },    // T 0000,0000,0101, P 0011, ...
  { .reg = 0x63, .table = 0x002, .page = 0x1, .val = 0x00A7 },    // T 0000,0000,0010, P 0001, ...
  { .reg = 0x63, .table = 0x007, .page = 0x4, .val = 0x007D },    // T 0000,0000,0111, P 0100, ...
  { .reg = 0x64, .table = 0x006, .page = 0x1, .val = 0xA6AA },    // T 0000,0000,0110, P 0001, MFR_FREQ_DET
  { .reg = 0x64, .table = 0x004, .page = 0x2, .val = 0xA6AA },    // T 0000,0000,0100, P 0010, ...
  { .reg = 0x64, .table = 0x002, .page = 0x2, .val = 0x93AA },    // T 0000,0000,0010, P 0010, ...
  { .reg = 0x64, .table = 0x001, .page = 0x3, .val = 0xAAAA },    // T 0000,0000,0001, P 0011, ...
  { .reg = 0x64, .table = 0x007, .page = 0x4, .val = 0x9F9F },    // T 0000,0000,0111, P 0100, ...
  { .reg = 0x65, .table = 0x001, .page = 0x1, .val = 0x8EC3 },    // T 0000,0000,0001, P 0001, MFR_PWR_DLY
  { .reg = 0x65, .table = 0x006, .page = 0x1, .val = 0xAEC3 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x65, .table = 0x007, .page = 0x6, .val = 0x00C3 },    // T 0000,0000,0111, P 0110, ...
  { .reg = 0x66, .table = 0x003, .page = 0x1, .val = 0x20EF },    // T 0000,0000,0011, P 0001, MFR_PWM_MINTIME_SET
  { .reg = 0x66, .table = 0x004, .page = 0x1, .val = 0x30EF },    // T 0000,0000,0100, P 0001, ...
  { .reg = 0x67, .table = 0x002, .page = 0x1, .val = 0x3294 },    // T 0000,0000,0010, P 0001, MFR_MINOFF_TIME
  { .reg = 0x67, .table = 0x001, .page = 0x1, .val = 0x3210 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x67, .table = 0x004, .page = 0x1, .val = 0x3295 },    // T 0000,0000,0100, P 0001, ...
  { .reg = 0x67, .table = 0x004, .page = 0x2, .val = 0x328C },    // T 0000,0000,0100, P 0010, ...
  { .reg = 0x67, .table = 0x002, .page = 0x2, .val = 0x318A },    // T 0000,0000,0010, P 0010, ...
  { .reg = 0x67, .table = 0x001, .page = 0x2, .val = 0x338D },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x67, .table = 0x001, .page = 0x4, .val = 0x328D },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x67, .table = 0x006, .page = 0x4, .val = 0x3290 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x68, .table = 0x006, .page = 0x1, .val = 0x2BFF },    // T 0000,0000,0110, P 0001, MFR_VO_COMP_MAX
  { .reg = 0x68, .table = 0x001, .page = 0x1, .val = 0x2AFF },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x68, .table = 0x006, .page = 0x4, .val = 0x40FF },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x68, .table = 0x001, .page = 0x6, .val = 0x00FF },    // T 0000,0000,0001, P 0110, ...
  { .reg = 0x68, .table = 0x006, .page = 0x2, .val = 0x00FF },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x69, .table = 0x006, .page = 0x1, .val = 0xF864 },    // T 0000,0000,0110, P 0001, MFR_PHS_CFG
  { .reg = 0x69, .table = 0x001, .page = 0x1, .val = 0xF854 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x6A, .table = 0x006, .page = 0x1, .val = 0xAAAA },    // T 0000,0000,0110, P 0001, MFR_PSI_TRIM_1
  { .reg = 0x6A, .table = 0x001, .page = 0x1, .val = 0xABBC },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x6A, .table = 0x006, .page = 0x2, .val = 0x8888 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x6A, .table = 0x001, .page = 0x2, .val = 0x00BC },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x6A, .table = 0x002, .page = 0x4, .val = 0x0EEE },    // T 0000,0000,0010, P 0100, ...
  { .reg = 0x6A, .table = 0x001, .page = 0x4, .val = 0x00FF },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x6A, .table = 0x004, .page = 0x4, .val = 0x0888 },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x6B, .table = 0x001, .page = 0x1, .val = 0x000A },    // T 0000,0000,0001, P 0001, MFR_PSI_TRIM_2
  { .reg = 0x6B, .table = 0x006, .page = 0x1, .val = 0xAAAA },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x6C, .table = 0x001, .page = 0x1, .val = 0x078F },    // T 0000,0000,0001, P 0001, MFR_PROTECT_CFG
  { .reg = 0x6C, .table = 0x006, .page = 0x1, .val = 0xA70F },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x6C, .table = 0x006, .page = 0x2, .val = 0x070F },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x6C, .table = 0x006, .page = 0x4, .val = 0x000F },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x6C, .table = 0x001, .page = 0x6, .val = 0x008F },    // T 0000,0000,0001, P 0110, ...
  { .reg = 0x6D, .table = 0x002, .page = 0x6, .val = 0x3000 },    // T 0000,0000,0010, P 0110, MFR_DOWN_PLATFORM
  { .reg = 0x6D, .table = 0x005, .page = 0x7, .val = 0xF000 },    // T 0000,0000,0101, P 0111, ...
  { .reg = 0x6D, .table = 0x002, .page = 0x1, .val = 0xF000 },    // T 0000,0000,0010, P 0001, ...
  { .reg = 0x6E, .table = 0x007, .page = 0x1, .val = 0x18EF },    // T 0000,0000,0111, P 0001, MFR_DYNAMIC_CTRL
  { .reg = 0x6E, .table = 0x006, .page = 0x6, .val = 0x18EF },    // T 0000,0000,0110, P 0110, ...
  { .reg = 0x6E, .table = 0x001, .page = 0x6, .val = 0x08BF },    // T 0000,0000,0001, P 0110, ...
  { .reg = 0x6F, .table = 0x007, .page = 0x7, .val = 0x0641 },    // T 0000,0000,0111, P 0111, MFR_UVP_OVP_DELAY
  { .reg = 0x70, .table = 0x007, .page = 0x1, .val = 0x0010 },    // T 0000,0000,0111, P 0001, MFR_APS_HYS
  { .reg = 0x70, .table = 0x006, .page = 0x2, .val = 0x0040 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x70, .table = 0x001, .page = 0x2, .val = 0x0080 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x70, .table = 0x006, .page = 0x4, .val = 0x004D },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x70, .table = 0x001, .page = 0x4, .val = 0x0033 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x71, .table = 0x007, .page = 0x1, .val = 0x2010 },    // T 0000,0000,0111, P 0001, MFR_APS_THRESHOLD
  { .reg = 0x71, .table = 0x001, .page = 0x2, .val = 0xFF80 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x71, .table = 0x006, .page = 0x2, .val = 0x8040 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x71, .table = 0x007, .page = 0x4, .val = 0x804D },    // T 0000,0000,0111, P 0100, ...
  { .reg = 0x72, .table = 0x001, .page = 0x7, .val = 0x0499 },    // T 0000,0000,0001, P 0111, MFR_PLATFORM_SET
  { .reg = 0x72, .table = 0x006, .page = 0x7, .val = 0x049E },    // T 0000,0000,0110, P 0111, ...
  { .reg = 0x73, .table = 0x004, .page = 0x1, .val = 0x401F },    // T 0000,0000,0100, P 0001, MFR_DROOP_SET
  { .reg = 0x73, .table = 0x002, .page = 0x1, .val = 0x4022 },    // T 0000,0000,0010, P 0001, ...
  { .reg = 0x73, .table = 0x001, .page = 0x1, .val = 0x581F },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x73, .table = 0x006, .page = 0x2, .val = 0x4066 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x73, .table = 0x001, .page = 0x2, .val = 0x5866 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x73, .table = 0x006, .page = 0x4, .val = 0x6240 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x73, .table = 0x001, .page = 0x4, .val = 0x5B34 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x74, .table = 0x007, .page = 0x7, .val = 0x0801 },    // T 0000,0000,0111, P 0111, MFR_APS_DECAY_TIME
  { .reg = 0x75, .table = 0x006, .page = 0x1, .val = 0x4B66 },    // T 0000,0000,0110, P 0001, OVUV_OCWARN_THRESHOLD
  { .reg = 0x75, .table = 0x001, .page = 0x1, .val = 0x5466 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x75, .table = 0x006, .page = 0x2, .val = 0x6466 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x75, .table = 0x001, .page = 0x2, .val = 0x6866 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x75, .table = 0x001, .page = 0x4, .val = 0x3C66 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x75, .table = 0x006, .page = 0x4, .val = 0x2866 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x76, .table = 0x007, .page = 0x1, .val = 0x5B42 },    // T 0000,0000,0111, P 0001, TOTAL_OCP_SET
  { .reg = 0x76, .table = 0x007, .page = 0x2, .val = 0x7842 },    // T 0000,0000,0111, P 0010, ...
  { .reg = 0x76, .table = 0x007, .page = 0x4, .val = 0x4042 },    // T 0000,0000,0111, P 0100, ...
  { .reg = 0x77, .table = 0x007, .page = 0x1, .val = 0x0102 },    // T 0000,0000,0111, P 0001, MFR_SVI3_VERSION_ID
  { .reg = 0x78, .table = 0x007, .page = 0x1, .val = 0x2594 },    // T 0000,0000,0111, P 0001, MFR_SVI3_PSYS_SR_IOUT
  { .reg = 0x78, .table = 0x006, .page = 0x2, .val = 0x2512 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x78, .table = 0x001, .page = 0x6, .val = 0x2511 },    // T 0000,0000,0001, P 0110, ...
  { .reg = 0x78, .table = 0x006, .page = 0x4, .val = 0x2511 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x79, .table = 0x007, .page = 0x7, .val = 0x00A5 },    // T 0000,0000,0111, P 0111, MFR_SVI3_VOUT_OFFSET_OTP_THD
  { .reg = 0x7A, .table = 0x007, .page = 0x1, .val = 0x8200 },    // T 0000,0000,0111, P 0001, MFR_SVI3_DECAY_CONFIG
  { .reg = 0x7A, .table = 0x007, .page = 0x6, .val = 0x0000 },    // T 0000,0000,0111, P 0110, ...
  { .reg = 0x7B, .table = 0x001, .page = 0x1, .val = 0xE1F4 },    // T 0000,0000,0001, P 0001, SVI3_CONFIG
  { .reg = 0x7B, .table = 0x006, .page = 0x1, .val = 0x41F4 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x7C, .table = 0x001, .page = 0x1, .val = 0xD344 },    // T 0000,0000,0001, P 0001, MFR_DEBUG
  { .reg = 0x7C, .table = 0x006, .page = 0x1, .val = 0xD044 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x7C, .table = 0x006, .page = 0x2, .val = 0x3931 },    // T 0000,0000,0110, P 0010, ...
  { .reg = 0x7C, .table = 0x001, .page = 0x2, .val = 0x39B8 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x7C, .table = 0x001, .page = 0x4, .val = 0x2071 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x7C, .table = 0x006, .page = 0x4, .val = 0x3371 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x7D, .table = 0x004, .page = 0x1, .val = 0x0778 },    // T 0000,0000,0100, P 0001, DIFFERENTIAL_FUNCTION
  { .reg = 0x7D, .table = 0x001, .page = 0x1, .val = 0x0678 },    // T 0000,0000,0001, P 0001, ...
  { .reg = 0x7D, .table = 0x002, .page = 0x1, .val = 0x0F7A },    // T 0000,0000,0010, P 0001, ...
  { .reg = 0x7D, .table = 0x002, .page = 0x2, .val = 0x0178 },    // T 0000,0000,0010, P 0010, ...
  { .reg = 0x7D, .table = 0x004, .page = 0x2, .val = 0x1578 },    // T 0000,0000,0100, P 0010, ...
  { .reg = 0x7D, .table = 0x001, .page = 0x2, .val = 0x0378 },    // T 0000,0000,0001, P 0010, ...
  { .reg = 0x7D, .table = 0x006, .page = 0x4, .val = 0x0F78 },    // T 0000,0000,0110, P 0100, ...
  { .reg = 0x7D, .table = 0x001, .page = 0x4, .val = 0x1068 },    // T 0000,0000,0001, P 0100, ...
  { .reg = 0x7E, .table = 0x007, .page = 0x1, .val = 0x0153 },    // T 0000,0000,0111, P 0001, MFR_CTL_CFG1
  { .reg = 0x7F, .table = 0x001, .page = 0x1, .val = 0xC807 },    // T 0000,0000,0001, P 0001, MFR_CTL_CFG2
  { .reg = 0x7F, .table = 0x006, .page = 0x1, .val = 0xC007 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x82, .table = 0x007, .page = 0x1, .val = 0x0000 },    // T 0000,0000,0111, P 0001, MFR_I2C_PASSWORD
  { .reg = 0x83, .table = 0x001, .page = 0x1, .val = 0x9201 },    // T 0000,0000,0001, P 0001, MFR_DEBUG_CFG
  { .reg = 0x83, .table = 0x006, .page = 0x1, .val = 0x9785 },    // T 0000,0000,0110, P 0001, ...
  { .reg = 0x84, .table = 0x007, .page = 0x3, .val = 0x4003 },    // T 0000,0000,0111, P 0011, MFR_TRANS_CFG
  { .reg = 0x84, .table = 0x007, .page = 0x4, .val = 0x4103 },    // T 0000,0000,0111, P 0100, ...
  { .reg = 0x85, .table = 0x006, .page = 0x1, .val = 0x001C },    // T 0000,0000,0110, P 0001, PRODUCT_DATA_CODE
  { .reg = 0x85, .table = 0x001, .page = 0x1, .val = 0x0013 },    // T 0000,0000,0001, P 0001, CODE_REV
  { .reg = 0x85, .table = 0x002, .page = 0x2, .val = 0x2514 },    // T 0000,0000,0010, P 0010, CODE_REV
  { .reg = 0x85, .table = 0x004, .page = 0x2, .val = 0x2506 },    // T 0000,0000,0100, P 0010, CODE_REV
  { .reg = 0x85, .table = 0x001, .page = 0x2, .val = 0x2513 },    // T 0000,0000,0001, P 0010, CODE_REV
  { .reg = 0x85, .table = 0x007, .page = 0x4, .val = 0x0000 },    // T 0000,0000,0111, P 0100, CODE_REV

  { .reg = 0xFF, .table = 0x000, .page = 0x0, .val = 0xFFFF }
};


#define VR_CFG_TABLE_0     (0)      // v2513  MP2825GQKT-0013-rev13.csv
#define VR_CFG_TABLE_1     (1)      // v2514  MP2825GQKT-001C-rev14.csv
#define VR_CFG_TABLE_2     (2)      // v2506  MP2825GQKT-001C_rev06_KoratPlus_20240701.csv
#define VR_CFG_TABLE_3     (3)      // v458A  MP2845A_Lilac_45W_Rev10.csv
#define VR_CFG_TABLE_4     (4)      // v458B  MP2845A_Mayan DAP_25W_Rev11.csv
#define VR_CFG_TABLE_5     (5)      // v458B  MP2845A_Mayan DAP_45W_Rev11.csv
#define VR_CFG_TABLE_6     (6)      // v458B  MP2845A_Mayan_25W_Rev11.csv
#define VR_CFG_TABLE_7     (7)      // v458B  MP2845A_Mayan_45W_Rev11.csv

/**
 * This function need to be maintained manually
 *
 * !!NOTE!! need to ensure the conversion is correct once VR_CFG_TABLE_x macros are updated.
 * 
 *  - BRDID_isLilac    // True if Lilac or LilacDAP
 *  - BRDID_isMayan    // True if Mayan or MayanDAP
 *  - BRDID_isDAP      // True if LilacDAP or MayanDAP
 *  - BRDID_is54WMax   // True if 54W Max for all board cases
 *  - BRDID_is25WMax   // True if 25W Max for all board cases
 */
uint32_t board_vrCfg_brdId2TabId(void)
{
	if (BRDID_isLilac || BRDID_isLilac_KD) {
		/* Lilac DAP */
		if (BRDID_isDAP) {
			if (BRDID_isReworkedTo54W)
				/* v4585  MP2845A_Rev05_Lilac DAP_45W.csv */
				return VR_CFG_TABLE_1;
			if (BRDID_isReworkedTo25W)
				/* v4585  MP2845A_Rev05_Lilac DAP_25W.csv */
				return VR_CFG_TABLE_0;

			if (BRDID_is25WMax)
				/* v4585  MP2845A_Rev05_Lilac DAP_25W.csv */
				return VR_CFG_TABLE_0;
			else if (BRDID_is54WMax)
				/* v4585  MP2845A_Rev05_Lilac DAP_45W.csv */
				return VR_CFG_TABLE_1;
		} else {
			/* Lilac none-DAP */
			if (BRDID_isReworkedTo54W)
				/* v4585  MP2845A_Rev05_Lilac_45W.csv */
				return VR_CFG_TABLE_3;
			if (BRDID_isReworkedTo25W)
				/* v4585  MP2845A_Rev05_Lilac_25W.csv */
				return VR_CFG_TABLE_2;

			if (BRDID_is25WMax)
				/* v4585  MP2845A_Rev05_Lilac_25W.csv */
				return VR_CFG_TABLE_2;
			else if (BRDID_is54WMax)
				/* v4585  MP2845A_Rev05_Lilac_45W.csv */
				return VR_CFG_TABLE_3;
		}
	}

	if (BRDID_isMayan || BRDID_isMayan_KD) {
		if (BRDID_isDAP) {
			if (BRDID_isReworkedTo54W)
				/* v4586  MP2845A_Rev06_Mayan DAP_45W.csv */
				return VR_CFG_TABLE_5;
			if (BRDID_isReworkedTo25W)
				/* v4586  MP2845A_Rev06_Mayan DAP_25W.csv */
				return VR_CFG_TABLE_4;

			if (BRDID_is25WMax)
				/* v4586  MP2845A_Rev06_Mayan DAP_25W.csv */
				return VR_CFG_TABLE_4;
			else
				/* v4586  MP2845A_Rev06_Mayan DAP_45W.csv */
				return VR_CFG_TABLE_5;
		} else {
			if (BRDID_isReworkedTo54W)
				/* v4586  MP2845A_Rev06_Mayan_45W.csv */
				return VR_CFG_TABLE_7;
			if (BRDID_isReworkedTo25W)
				/* v4586  MP2845A_Rev06_Mayan_25W.csv */
				return VR_CFG_TABLE_6;

			if (BRDID_is25WMax)
				/* v4586  MP2845A_Rev06_Mayan_25W.csv */
				return VR_CFG_TABLE_6;
			else
				/* v4586  MP2845A_Rev06_Mayan_45W.csv */
				return VR_CFG_TABLE_7;
		}
	}

	if (BRDID_isMoonglow) {
		/* Mayan_45W for Moonglow */
		return VR_CFG_TABLE_7;
	}
	
	if(BRDID_isBirmanPlus){
	if (brdId_isRevC() || BRDID_isBirmanPlus12L) {
		// return table 1 for RevC
		return VR_CFG_TABLE_1;
	}
	else {
		// return table 0 for RevB
		return VR_CFG_TABLE_0;
	}   
}

	if(BRDID_isKoratPlus){
		return VR_CFG_TABLE_2;
	}


	/**
	 * don't run further if VR is not detected.
	 */
	LOG_ERR("Cannot detect VR Cfg table.");
	dev_svi3_onFail();

	assert(0);
	return 0xFFFFFFFF;
}

/**
 * @brief read the vr module register value
 *
 * @param     tabId:           vr table id
 * @param     pageId:          vr table page id
 * @param     reg:             vr register
 * @retval register value.
 */
uint16_t board_vrCfg_getRegSetting(uint32_t tabId, uint8_t pageId, uint8_t reg)
{
	/* search from the last item */
	for (uint32_t i = 0; g_svi3VrCfg[i].reg != 0xFF; i++) {
		if ((g_svi3VrCfg[i].table & (1 << tabId)) &&
			(g_svi3VrCfg[i].reg == reg) &&
			(g_svi3VrCfg[i].page & (1 << pageId))) {
			return g_svi3VrCfg[i].val;
		}
	}

	return 0xFFFF;
}

/**
 * @brief read the vr table version
 *
 * @param     tabId:           vr table id
 * @retval vr table value.
 */
uint16_t board_vrCfg_getTabVersion(uint32_t tabId)
{
	/* search from the last item */
	uint32_t i = sizeof(g_svi3VrCfg) / sizeof(DEV_SVI3_CPMPRESSED);
	while (--i) {
		if ((g_svi3VrCfg[i].table & (1 << tabId)) &&
			(g_svi3VrCfg[i].reg == DEV_SVI3_CMD_CODE_REV) &&
			(g_svi3VrCfg[i].page & (1))) {
			return g_svi3VrCfg[i].val;
		}
	}

	return 0xFFFF;
}

/**
 * @brief dump the vr module all register value for debug
 *
 */
void board_vrCfg_dumpAllRegisters(void)
{
#if (BOARD_VR_DUMP_ENABLE)
	for (uint8_t reg = 1; reg < 0x90; reg ++) {
		dev_svi3_dumpOneRegister(reg);
	}
#endif
}

/**
 * @brief set up the vr module VDD core power rail
 *
 */
void board_vrCfg_setupVddCore(void)
{
	/**
	 * The VR I2C interface is off if it had entered low power mode
	 */
	if (_s_isInVrLowPowerMode)
		return;
	
	/**
	 * VDDCORE BOOT VID 0V 	--> Reg 61h Page0 to "0x0307"
	 * Confirmed by email "Boot VID of Lilac and Mayan"
	 * change the VDDCORE boot VID to 1.1V (0x0307)
	 */
	DEV_SVI3_REG_ITEM bootVid = {0x61, {0x0307, 0xFFFF, 0xFFFF, 0xFFFF}};
	dev_svi3_applyOneRow(&bootVid);
	/**
	 * Enable VR low power mode: set bit [14:11] to 4'b1111
	 * After this command the VR I2C interface will be turned off
	 */
	DEV_SVI3_REG_ITEM setLowPwr = {0x7C, {0x7A44, 0xFFFF, 0xFFFF, 0xFFFF}};
	dev_svi3_applyOneRow(&setLowPwr);

	_s_isInVrLowPowerMode = true;
}

/**
 * @brief exit the low power mode
 *
 */
void board_vrCfg_exitLowPwrMode(void)
{
	_s_isInVrLowPowerMode = false;
}

/**
 * @brief single vr module init
 *
 * @param     slvAddr:         vr slave address
 */
void board_vrCfg_porInit(uint8_t slvAddr)
{
	dev_svi3_set_slave_address(slvAddr);
	/* Wait for device ready */
	k_timer_start(&vrReadyTimer,K_MSEC(800),K_NO_WAIT);
	do {
		if (dev_svi3_ready())
			break;
	} while (k_timer_status_get(&vrReadyTimer) == 0);

	if (!dev_svi3_ready()) {
		LOG_ERR("SVI3 is not ready.");
		dev_svi3_onFail();
	}

	/* for debug vr cfg */
#if BOARD_VR_DUMP_ENABLE
	board_vrCfg_dumpAllRegisters();
#endif

	/**
	 * collect info
	 */
	uint16_t cfgVer = dev_svi3_getCodeRev();                     			  /* the taking effect version */
	uint32_t vrCfgTableId = board_vrCfg_brdId2TabId();            			  /* calculate which table should be used from the compressed config file */
	uint16_t targetVer = board_vrCfg_getTabVersion(vrCfgTableId);  			  /* get the version in config file */
	uint16_t phaseSetting = board_vrCfg_getRegSetting(vrCfgTableId, 0, 0x64); /* Bit 11 of Reg 0x64 page 0 is the one for 54W vs. 25W */

	/**
	 * read reg 0x64 of page0
	 */
	dev_svi3_switchPage(0);
	uint16_t phaseValue = dev_svi3_readRegister(0x64);

	/**
	 * VR CORE_REV start from 0x4581 (Lilac_TV)
	 * This check ensure we don't have an unexpected VR CONFIG running.
	 */
	if (cfgVer < 0x4581 || cfgVer > 0xFF00) {
		LOG_ERR("Unexpected CODE_REV (0x83) version.");
		dev_svi3_onFail();
	}
	if (targetVer < 0x4581 || targetVer > 0xFF00) {
		LOG_ERR("Unexpected version in VR Cfg file.");
		dev_svi3_onFail();
	}
	LOG_WRN("SVI3 CodeVER: Reg 0x83 Page0 %04X, targetVer %04X", cfgVer, targetVer);
	LOG_WRN("SVI3 25W-54W: Reg 0x64 Page0 %04X, targetVer %04X", phaseValue, phaseSetting);

	if ((cfgVer != targetVer ) ||
		(phaseValue != phaseSetting) ||             /* if phase define is different, update the whole table */
		(VR_CFG_DEBUG_VERSION == targetVer)) {       /* if it is DEBUG VERSION, always flash the table */

		LOG_ERR("SVI3 loading VrCfg table %d", vrCfgTableId);
		postcode_led_hub_32bit_turnOn(16);  // trun on LEDs
		postcode_led_hub_print("load-VRM"); // show warning message

		k_msleep(10);      // 10ms delay

		dev_svi3_applyCompressedTable(g_svi3VrCfg, vrCfgTableId);
		dev_svi3_flushConfig();

		postcode_led_hub_32bit_reset();
		postcode_led_hub_32bit_turnOff();
	}

	/* for debug vr cfg */
	board_vrCfg_setupVddCore();
}

/**
 * @brief vr module init
 *
 */
void board_vrCfg_vr_init(void)
{
    board_vrCfg_porInit(MP2845_I2C_ADDRESS);
}