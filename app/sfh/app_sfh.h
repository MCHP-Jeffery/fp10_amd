/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __APP_SFH_H__
#define __APP_SFH_H__

#include <zephyr.h>
#define APP_SCH_PKG_LEN 4
typedef union
{
    uint32_t sfhPkg;
    struct
    {
        uint8_t addr;
        uint8_t isRead : 1;
        uint8_t reserved : 7;
        union
        {
            bool booldata;
            uint8_t u8data;
            uint16_t u16data;
        } data;
    } f;
} APP_SCH_PKG;

typedef struct
{
    uint8_t ui8Addr;
    void (*pfnHandler)(uint8_t isRead, uint16_t data);
} APP_SFH_HANDLER_TABLE;

void app_sfh_Rx(void);
void app_sfh_readTx(uint8_t addr);
void app_sfh_writeTx(uint8_t addr);
int app_sfh_findTableId(uint8_t addr);
void app_sfh_init (void);
void app_sfh_testHandler(uint8_t isRead, uint16_t data);
void app_sfh_reservedHandler(uint8_t isRead, uint16_t data);
void app_sfh_platformOperatingModeHandler(uint8_t isRead, uint16_t data);
void app_sfh_keyboardEnableHandler(uint8_t isRead, uint16_t data);
void app_sfh_onDeskOrLapHandler(uint8_t isRead, uint16_t data);
void app_sfh_lidSwitchHandler(uint8_t isRead, uint16_t data);
void app_sfh_calibratedAmbientLightSensorHandler(uint8_t isRead, uint16_t data);
void app_sfh_calibratedRedColorValueHandler(uint8_t isRead, uint16_t data);
void app_sfh_calibratedGreenColorValueHandler(uint8_t isRead, uint16_t data);
void app_sfh_calibratedBlueColorValueHandler(uint8_t isRead, uint16_t data);
void app_sfh_calibratedIRValueHandler(uint8_t isRead, uint16_t data);
void app_sfh_thermalSensor1Handler(uint8_t isRead, uint16_t data);
void app_sfh_thermalSensor2Handler(uint8_t isRead, uint16_t data);
void app_sfh_thermalSensor3Handler(uint8_t isRead, uint16_t data);
void app_sfh_powerProfileSettingHandler(uint8_t isRead, uint16_t data);
void app_sfh_fanPolicySettingHandler(uint8_t isRead, uint16_t data);
void app_sfh_customSensorFlagsHandler(uint8_t isRead, uint16_t data);
void app_sfh_gpioExpanderHandler(uint8_t isRead, uint16_t data);
#endif // end of __APP_SFH_H__
