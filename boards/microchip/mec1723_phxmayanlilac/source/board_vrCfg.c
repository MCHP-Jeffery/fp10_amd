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

  { .reg = 0x00, .table = 0x0FF, .page = 0x1, .val =   0x00 },    // T 0000,1111,1111, P 0001, PAGE
  { .reg = 0x00, .table = 0x0FF, .page = 0x2, .val =   0x01 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x00, .table = 0x0FF, .page = 0x4, .val =   0x02 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x00, .table = 0x0FF, .page = 0x8, .val =   0x03 },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x01, .table = 0x0FF, .page = 0xF, .val =   0x80 },    // T 0000,1111,1111, P 1111, OPERATION
  { .reg = 0x50, .table = 0x0FF, .page = 0x7, .val = 0x066C },    // T 0000,1111,1111, P 0111, MFR_SLOPE_SET_1PHS
  { .reg = 0x50, .table = 0x0FB, .page = 0x8, .val = 0x146C },    // T 0000,1111,1011, P 1000, ...
  { .reg = 0x50, .table = 0x004, .page = 0x8, .val = 0x136C },    // T 0000,0000,0100, P 1000, ...
  { .reg = 0x51, .table = 0x07F, .page = 0x1, .val = 0x0E42 },    // T 0000,0111,1111, P 0001, MFR_SLOPE_SET_2PHS
  { .reg = 0x51, .table = 0x080, .page = 0x1, .val = 0x0C28 },    // T 0000,1000,0000, P 0001, ...
  { .reg = 0x51, .table = 0x0FF, .page = 0xA, .val = 0x0842 },    // T 0000,1111,1111, P 1010, ...
  { .reg = 0x52, .table = 0x001, .page = 0x1, .val = 0x0C28 },    // T 0000,0000,0001, P 0001, MFR_SLOPE_SET_3PHS
  { .reg = 0x52, .table = 0x080, .page = 0x1, .val = 0x161E },    // T 0000,1000,0000, P 0001, ...
  { .reg = 0x52, .table = 0x07E, .page = 0x1, .val = 0x1628 },    // T 0000,0111,1110, P 0001, ...
  { .reg = 0x53, .table = 0x080, .page = 0x1, .val = 0x1E19 },    // T 0000,1000,0000, P 0001, MFR_SLOPE_SET_4PHS
  { .reg = 0x53, .table = 0x06E, .page = 0x1, .val = 0x1E1E },    // T 0000,0110,1110, P 0001, ...
  { .reg = 0x53, .table = 0x011, .page = 0x1, .val = 0x0E1E },    // T 0000,0001,0001, P 0001, ...
  { .reg = 0x53, .table = 0x0FF, .page = 0x4, .val = 0x0000 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x54, .table = 0x0FF, .page = 0x1, .val = 0x3010 },    // T 0000,1111,1111, P 0001, MFR_SLOPE_SET_5PHS
  { .reg = 0x54, .table = 0x0FF, .page = 0x4, .val = 0x0000 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x55, .table = 0x0FF, .page = 0x1, .val = 0x0469 },    // T 0000,1111,1111, P 0001, MFR_SLOPE_SET_DCM
  { .reg = 0x55, .table = 0x044, .page = 0x4, .val = 0x0464 },    // T 0000,0100,0100, P 0100, ...
  { .reg = 0x55, .table = 0x0BB, .page = 0x6, .val = 0x0496 },    // T 0000,1011,1011, P 0110, ...
  { .reg = 0x55, .table = 0x044, .page = 0x2, .val = 0x0496 },    // T 0000,0100,0100, P 0010, ...
  { .reg = 0x55, .table = 0x040, .page = 0x8, .val = 0x1232 },    // T 0000,0100,0000, P 1000, ...
  { .reg = 0x55, .table = 0x008, .page = 0x8, .val = 0x1037 },    // T 0000,0000,1000, P 1000, ...
  { .reg = 0x55, .table = 0x004, .page = 0x8, .val = 0x1332 },    // T 0000,0000,0100, P 1000, ...
  { .reg = 0x55, .table = 0x033, .page = 0x8, .val = 0x143E },    // T 0000,0011,0011, P 1000, ...
  { .reg = 0x55, .table = 0x080, .page = 0x8, .val = 0x1237 },    // T 0000,1000,0000, P 1000, ...
  { .reg = 0x56, .table = 0x0FF, .page = 0xF, .val = 0x0000 },    // T 0000,1111,1111, P 1111, MFR_SLOPE_SET_EXT
  { .reg = 0x57, .table = 0x0CC, .page = 0x1, .val = 0xF6C8 },    // T 0000,1100,1100, P 0001, IOUT_CAL_OFFSET_GAIN
  { .reg = 0x57, .table = 0x033, .page = 0x1, .val = 0xF6CD },    // T 0000,0011,0011, P 0001, ...
  { .reg = 0x57, .table = 0x0FF, .page = 0x2, .val = 0x00CD },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x57, .table = 0x00C, .page = 0x4, .val = 0x00C8 },    // T 0000,0000,1100, P 0100, ...
  { .reg = 0x57, .table = 0x033, .page = 0x4, .val = 0x00C3 },    // T 0000,0011,0011, P 0100, ...
  { .reg = 0x57, .table = 0x0C0, .page = 0x4, .val = 0x14CD },    // T 0000,1100,0000, P 0100, ...
  { .reg = 0x57, .table = 0x030, .page = 0x8, .val = 0xE2B9 },    // T 0000,0011,0000, P 1000, ...
  { .reg = 0x57, .table = 0x00C, .page = 0x8, .val = 0xFCB4 },    // T 0000,0000,1100, P 1000, ...
  { .reg = 0x57, .table = 0x003, .page = 0x8, .val = 0x14B7 },    // T 0000,0000,0011, P 1000, ...
  { .reg = 0x57, .table = 0x0C0, .page = 0x8, .val = 0x32C3 },    // T 0000,1100,0000, P 1000, ...
  { .reg = 0x58, .table = 0x0FF, .page = 0x1, .val = 0xB50A },    // T 0000,1111,1111, P 0001, MFR_CB_SATU_PI
  { .reg = 0x58, .table = 0x0FF, .page = 0xA, .val = 0x000A },    // T 0000,1111,1111, P 1010, ...
  { .reg = 0x59, .table = 0x0FF, .page = 0xF, .val = 0xA020 },    // T 0000,1111,1111, P 1111, MFR_VCAL_PI
  { .reg = 0x5A, .table = 0x0FF, .page = 0x7, .val = 0x8000 },    // T 0000,1111,1111, P 0111, OCP_CAL_GAIN_OFFSET
  { .reg = 0x5A, .table = 0x0FF, .page = 0x8, .val = 0x2000 },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x5B, .table = 0x0FF, .page = 0xF, .val = 0x7BA4 },    // T 0000,1111,1111, P 1111, MFR_CUR_GAIN_OFFSET
  { .reg = 0x5C, .table = 0x0FF, .page = 0x1, .val = 0x0000 },    // T 0000,1111,1111, P 0001, MFR_CS_OFFSET32
  { .reg = 0x5D, .table = 0x0FF, .page = 0x1, .val = 0x0000 },    // T 0000,1111,1111, P 0001, MFR_CS_OFFSET54
  { .reg = 0x5E, .table = 0x0FF, .page = 0xF, .val = 0x3214 },    // T 0000,1111,1111, P 1111, MFR_TEMP_GAIN_OFFSET
  { .reg = 0x5F, .table = 0x0FF, .page = 0x4, .val = 0x9B30 },    // T 0000,1111,1111, P 0100, MFR_RAIL_CTRL1
  { .reg = 0x5F, .table = 0x0FF, .page = 0xB, .val = 0x6CE0 },    // T 0000,1111,1111, P 1011, ...
  { .reg = 0x60, .table = 0x0FF, .page = 0x1, .val = 0x2CA1 },    // T 0000,1111,1111, P 0001, MFR_RAIL_CTRL2
  { .reg = 0x60, .table = 0x0FF, .page = 0x2, .val = 0x08A5 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x60, .table = 0x04C, .page = 0x4, .val = 0x8511 },    // T 0000,0100,1100, P 0100, ...
  { .reg = 0x60, .table = 0x0B3, .page = 0x4, .val = 0x0511 },    // T 0000,1011,0011, P 0100, ...
  { .reg = 0x60, .table = 0x0FF, .page = 0x8, .val = 0x0061 },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x61, .table = 0x0FF, .page = 0x1, .val = 0x0307 },    // T 0000,1111,1111, P 0001, MFR_TRANS_VR_BOOT
  { .reg = 0x61, .table = 0x0FF, .page = 0xE, .val = 0x0306 },    // T 0000,1111,1111, P 1110, ...
  { .reg = 0x62, .table = 0x0FF, .page = 0xF, .val = 0x44C8 },    // T 0000,1111,1111, P 1111, VOUT_COMMAND
  { .reg = 0x63, .table = 0x0FF, .page = 0x1, .val = 0x7AA0 },    // T 0000,1111,1111, P 0001, MFR_PHS_CFG_ADDR
  { .reg = 0x64, .table = 0x055, .page = 0x1, .val = 0x08A7 },    // T 0000,0101,0101, P 0001, MFR_SW_PRD_SET
  { .reg = 0x64, .table = 0x0FF, .page = 0x6, .val = 0x00A7 },    // T 0000,1111,1111, P 0110, ...
  { .reg = 0x64, .table = 0x0AA, .page = 0x1, .val = 0x00A7 },    // T 0000,1010,1010, P 0001, ...
  { .reg = 0x64, .table = 0x0FF, .page = 0x8, .val = 0x007D },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x65, .table = 0x0FF, .page = 0x7, .val = 0xAAA9 },    // T 0000,1111,1111, P 0111, MFR_FREQ_DET
  { .reg = 0x65, .table = 0x0FF, .page = 0x8, .val = 0x9F9F },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x66, .table = 0x0FF, .page = 0x1, .val = 0x0E83 },    // T 0000,1111,1111, P 0001, MFR_PWR_DLY
  { .reg = 0x66, .table = 0x0FF, .page = 0x2, .val = 0x00C3 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x66, .table = 0x0FF, .page = 0xC, .val = 0x0083 },    // T 0000,1111,1111, P 1100, ...
  { .reg = 0x67, .table = 0x080, .page = 0x1, .val = 0x40EC },    // T 0000,1000,0000, P 0001, MFR_PWM_MINTIME_SET
  { .reg = 0x67, .table = 0x07F, .page = 0x1, .val = 0x40EF },    // T 0000,0111,1111, P 0001, ...
  { .reg = 0x68, .table = 0x080, .page = 0x1, .val = 0x220F },    // T 0000,1000,0000, P 0001, MFR_MINOFF_TIME
  { .reg = 0x68, .table = 0x040, .page = 0x1, .val = 0x2410 },    // T 0000,0100,0000, P 0001, ...
  { .reg = 0x68, .table = 0x011, .page = 0x1, .val = 0x220C },    // T 0000,0001,0001, P 0001, ...
  { .reg = 0x68, .table = 0x022, .page = 0x1, .val = 0x218C },    // T 0000,0010,0010, P 0001, ...
  { .reg = 0x68, .table = 0x008, .page = 0x1, .val = 0x218D },    // T 0000,0000,1000, P 0001, ...
  { .reg = 0x68, .table = 0x004, .page = 0x1, .val = 0x2290 },    // T 0000,0000,0100, P 0001, ...
  { .reg = 0x68, .table = 0x0FF, .page = 0x6, .val = 0x0410 },    // T 0000,1111,1111, P 0110, ...
  { .reg = 0x68, .table = 0x088, .page = 0x8, .val = 0x028D },    // T 0000,1000,1000, P 1000, ...
  { .reg = 0x68, .table = 0x077, .page = 0x8, .val = 0x030E },    // T 0000,0111,0111, P 1000, ...
  { .reg = 0x69, .table = 0x0FF, .page = 0x1, .val = 0x80FF },    // T 0000,1111,1111, P 0001, MFR_VOUT_CMPS_MAX
  { .reg = 0x69, .table = 0x0FF, .page = 0xE, .val = 0x00FF },    // T 0000,1111,1111, P 1110, ...
  { .reg = 0x6A, .table = 0x008, .page = 0x1, .val = 0xE00E },    // T 0000,0000,1000, P 0001, MFR_VOUT_TRIM
  { .reg = 0x6A, .table = 0x040, .page = 0x4, .val = 0x000B },    // T 0000,0100,0000, P 0100, ...
  { .reg = 0x6A, .table = 0x008, .page = 0x4, .val = 0x000C },    // T 0000,0000,1000, P 0100, ...
  { .reg = 0x6A, .table = 0x004, .page = 0x4, .val = 0x0020 },    // T 0000,0000,0100, P 0100, ...
  { .reg = 0x6A, .table = 0x0B3, .page = 0x7, .val = 0x0000 },    // T 0000,1011,0011, P 0111, ...
  { .reg = 0x6A, .table = 0x044, .page = 0x3, .val = 0x0000 },    // T 0000,0100,0100, P 0011, ...
  { .reg = 0x6A, .table = 0x008, .page = 0x2, .val = 0x0000 },    // T 0000,0000,1000, P 0010, ...
  { .reg = 0x6A, .table = 0x033, .page = 0x8, .val = 0x0052 },    // T 0000,0011,0011, P 1000, ...
  { .reg = 0x6A, .table = 0x008, .page = 0x8, .val = 0x0070 },    // T 0000,0000,1000, P 1000, ...
  { .reg = 0x6A, .table = 0x080, .page = 0x8, .val = 0x0074 },    // T 0000,1000,0000, P 1000, ...
  { .reg = 0x6A, .table = 0x004, .page = 0x8, .val = 0x0061 },    // T 0000,0000,0100, P 1000, ...
  { .reg = 0x6A, .table = 0x040, .page = 0x8, .val = 0x0072 },    // T 0000,0100,0000, P 1000, ...
  { .reg = 0x6B, .table = 0x0FF, .page = 0x1, .val = 0xABBC },    // T 0000,1111,1111, P 0001, MFR_PSI_TRIM
  { .reg = 0x6B, .table = 0x0FF, .page = 0x2, .val = 0x09BC },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x6B, .table = 0x0FF, .page = 0x4, .val = 0x00BC },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x6B, .table = 0x0FF, .page = 0x8, .val = 0x00FF },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x6C, .table = 0x0FF, .page = 0x1, .val = 0x070F },    // T 0000,1111,1111, P 0001, MFR_PROTECT_CFG
  { .reg = 0x6C, .table = 0x0FF, .page = 0xE, .val = 0x000F },    // T 0000,1111,1111, P 1110, ...
  { .reg = 0x6D, .table = 0x0FF, .page = 0x1, .val = 0x00D2 },    // T 0000,1111,1111, P 0001, MFR_APSI_1PHL
  { .reg = 0x6D, .table = 0x0FF, .page = 0xE, .val = 0x00A3 },    // T 0000,1111,1111, P 1110, ...
  { .reg = 0x6E, .table = 0x0FF, .page = 0x1, .val = 0x011F },    // T 0000,1111,1111, P 0001, MFR_DYNAMIC_CTRL
  { .reg = 0x6E, .table = 0x0FF, .page = 0xE, .val = 0x012F },    // T 0000,1111,1111, P 1110, ...
  { .reg = 0x6F, .table = 0x0FF, .page = 0xF, .val = 0x0641 },    // T 0000,1111,1111, P 1111, MFR_UVP_OVP_DELAY
  { .reg = 0x70, .table = 0x0FF, .page = 0x1, .val = 0x2622 },    // T 0000,1111,1111, P 0001, VIN_ON_OFF_SET
  { .reg = 0x71, .table = 0x0FF, .page = 0x1, .val = 0xB028 },    // T 0000,1111,1111, P 0001, VIN_OV_UV_SET
  { .reg = 0x72, .table = 0x0C4, .page = 0x1, .val = 0x1A99 },    // T 0000,1100,0100, P 0001, MFR_PLATFORM_SET
  { .reg = 0x72, .table = 0x023, .page = 0x1, .val = 0x1C99 },    // T 0000,0010,0011, P 0001, ...
  { .reg = 0x72, .table = 0x018, .page = 0x1, .val = 0x1B99 },    // T 0000,0001,1000, P 0001, ...
  { .reg = 0x72, .table = 0x0FF, .page = 0x2, .val = 0x1A00 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x72, .table = 0x0FF, .page = 0x4, .val = 0x1E99 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x72, .table = 0x0FB, .page = 0x8, .val = 0x0B00 },    // T 0000,1111,1011, P 1000, ...
  { .reg = 0x72, .table = 0x004, .page = 0x8, .val = 0x0B59 },    // T 0000,0000,0100, P 1000, ...
  { .reg = 0x73, .table = 0x0C0, .page = 0x1, .val = 0x401F },    // T 0000,1100,0000, P 0001, MFR_DROOP_SET
  { .reg = 0x73, .table = 0x03F, .page = 0x1, .val = 0x4020 },    // T 0000,0011,1111, P 0001, ...
  { .reg = 0x73, .table = 0x0FF, .page = 0x2, .val = 0x4000 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x73, .table = 0x0FF, .page = 0x4, .val = 0x4066 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x73, .table = 0x0FF, .page = 0x8, .val = 0x4334 },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x74, .table = 0x0FF, .page = 0x2, .val = 0x4B32 },    // T 0000,1111,1111, P 0010, VOUT_CAP_MAX_MIN
  { .reg = 0x74, .table = 0x0FF, .page = 0xD, .val = 0x5A32 },    // T 0000,1111,1111, P 1101, ...
  { .reg = 0x75, .table = 0x055, .page = 0x1, .val = 0x3F66 },    // T 0000,0101,0101, P 0001, OVUV_OCWARN_THRESHOLD
  { .reg = 0x75, .table = 0x0AA, .page = 0x1, .val = 0x5466 },    // T 0000,1010,1010, P 0001, ...
  { .reg = 0x75, .table = 0x0FF, .page = 0x2, .val = 0x7166 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x75, .table = 0x0FF, .page = 0x4, .val = 0x6866 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x75, .table = 0x0FF, .page = 0x8, .val = 0xFF66 },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x76, .table = 0x0AA, .page = 0x1, .val = 0x5B42 },    // T 0000,1010,1010, P 0001, TOTAL_OCP_SET
  { .reg = 0x76, .table = 0x055, .page = 0x1, .val = 0x4442 },    // T 0000,0101,0101, P 0001, ...
  { .reg = 0x76, .table = 0x0FF, .page = 0x2, .val = 0x8042 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x76, .table = 0x0FF, .page = 0x4, .val = 0x7842 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x76, .table = 0x0FF, .page = 0x8, .val = 0xFF42 },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x77, .table = 0x0FF, .page = 0x1, .val = 0x0145 },    // T 0000,1111,1111, P 0001, MFR_SVI3_VERSION_ID
  { .reg = 0x77, .table = 0x0FF, .page = 0x2, .val = 0x9002 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x77, .table = 0x0FF, .page = 0x4, .val = 0x8802 },    // T 0000,1111,1111, P 0100, ...
  { .reg = 0x77, .table = 0x0FF, .page = 0x8, .val = 0x8002 },    // T 0000,1111,1111, P 1000, ...
  { .reg = 0x78, .table = 0x0FF, .page = 0x1, .val = 0x02A2 },    // T 0000,1111,1111, P 0001, MFR_MFG_ID_SCALE_VI
  { .reg = 0x78, .table = 0x0FF, .page = 0x2, .val = 0x0001 },    // T 0000,1111,1111, P 0010, ...
  { .reg = 0x78, .table = 0x0FF, .page = 0xC, .val = 0x0000 },    // T 0000,1111,1111, P 1100, ...
  { .reg = 0x79, .table = 0x0FF, .page = 0x1, .val = 0x0074 },    // T 0000,1111,1111, P 0001, SVI3_CONFIG_BOOT_SR
  { .reg = 0x7A, .table = 0x0FF, .page = 0x1, .val = 0x00FC },    // T 0000,1111,1111, P 0001, MFR_ROC_IMON_SET
  { .reg = 0x7B, .table = 0x0FF, .page = 0x1, .val = 0x02B8 },    // T 0000,1111,1111, P 0001, MFR_DEBUG1
  { .reg = 0x7C, .table = 0x0FF, .page = 0x1, .val = 0x1244 },    // T 0000,1111,1111, P 0001, MFR_DEBUG2
  { .reg = 0x7F, .table = 0x0FF, .page = 0x1, .val = 0x0100 },    // T 0000,1111,1111, P 0001, PRODUCT_DATA_CODE
  { .reg = 0x82, .table = 0x0FF, .page = 0x1, .val = 0x0000 },    // T 0000,1111,1111, P 0001, MFR_I2C_PASSWORD
  { .reg = 0x83, .table = 0x0F0, .page = 0x1, .val = 0x458B },    // T 0000,1111,0000, P 0001, CODE_REV
  { .reg = 0x83, .table = 0x00F, .page = 0x1, .val = 0x458A },    // T 0000,0000,1111, P 0001, ...

  { .reg = 0xFF, .table = 0x000, .page = 0x0, .val = 0xFFFF }
};

#define VR_CFG_TABLE_0     (0)      // v458A  MP2845A_Lilac DAP_25W_Rev10.csv
#define VR_CFG_TABLE_1     (1)      // v458A  MP2845A_Lilac DAP_45W_Rev10.csv
#define VR_CFG_TABLE_2     (2)      // v458A  MP2845A_Lilac_25W_Rev10.csv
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