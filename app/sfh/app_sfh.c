/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include "app_sfh.h"
#include <logging/log.h>
#include "u_rrq.h"
#include <drivers/i2c.h>
#include "board_config.h"
#include "i2c_hub.h"
#include "app_acpi.h"
LOG_MODULE_REGISTER(sfh,CONFIG_SFH_LOG_LEVEL);

uint16_t sfhReg[256] = {0};
APP_SCH_PKG schRxPkg;
APP_SCH_PKG schTxPkg;
bool isAddr = false;
uint8_t _s_i2cSlvTxQid;
uint8_t _s_i2cSlvRxQid;
int sfh_write_requested(struct i2c_slave_config *config);
int sfh_read_requested(struct i2c_slave_config *config, uint8_t *val);
int sfh_write_received(struct i2c_slave_config *config, uint8_t val);
int sfh_read_processed(struct i2c_slave_config *config, uint8_t *val);
int sfh_stop(struct i2c_slave_config *config);
bool g_Lid_Status;
const struct i2c_slave_callbacks sfhcallback =
{
    .write_requested = sfh_write_requested,
    .read_requested = sfh_read_requested,
    .write_received = sfh_write_received,
    .read_processed = sfh_read_processed,
    .stop = sfh_stop,
};
struct i2c_slave_config sfh_config =
{
    .address = SFH_I2C_SLAVE_ADDRESS,
    .callbacks = &sfhcallback,
};
static uint8_t _s_i2cSlvTx[64]; // I2C slave TX buffer
static uint8_t _s_i2cSlvRx[64]; // I2C slave RX buffer
uint8_t _s_i2cSlvTxQid = U_RRQ_INVALID_RRQ_ID;
uint8_t _s_i2cSlvRxQid = U_RRQ_INVALID_RRQ_ID;

const APP_SFH_HANDLER_TABLE app_sfh_handler_table[256] =
    {
        {0x00, app_sfh_reservedHandler}, //   Reserved / notification etc
        // {0x01, app_sfh_platformOperatingModeHandler},
        // {0x02, app_sfh_keyboardEnableHandler},
        // {0x03, app_sfh_onDeskOrLapHandler},
        // {0x04, app_sfh_reservedHandler},
        {0x05, app_sfh_lidSwitchHandler},
        // {0x06, app_sfh_reservedHandler},
        // {0x07, app_sfh_reservedHandler},
        // {0x08, app_sfh_reservedHandler},
        // {0x10, app_sfh_calibratedAmbientLightSensorHandler},
        // {0x12, app_sfh_calibratedRedColorValueHandler},
        // {0x14, app_sfh_calibratedGreenColorValueHandler},
        // {0x16, app_sfh_calibratedBlueColorValueHandler},
        // {0x18, app_sfh_calibratedIRValueHandler},
        // {0x20, app_sfh_thermalSensor1Handler},
        // {0x21, app_sfh_thermalSensor2Handler},
        // {0x22, app_sfh_thermalSensor3Handler},
        // {0x30, app_sfh_powerProfileSettingHandler},
        // {0x31, app_sfh_fanPolicySettingHandler},
        // {0x40, app_sfh_customSensorFlagsHandler},
        {0xA0, app_sfh_gpioExpanderHandler},
        {0x58, app_sfh_testHandler},
};

int sfh_write_requested(struct i2c_slave_config *config)
{
    isAddr = true;
    return 0;
}

int sfh_read_requested(struct i2c_slave_config *config, uint8_t *val)
{
    uint8_t i2c_data = 0;
    if (!u_rrq_isEmpty(_s_i2cSlvTxQid))
    {
        u_rrq_get(_s_i2cSlvTxQid, &i2c_data, 1);
        *val = i2c_data;
        LOG_DBG("I2C Slave write: %x", i2c_data);
    }
    /* Tx queue is empty, but cannot NAK. Send 0xFF */
    else
    {
        *val = 0xFF;
        LOG_DBG("I2C Slave write: 0xFF");
    }
    return 0;
}

int sfh_write_received(struct i2c_slave_config *config, uint8_t val)
{
    uint8_t i2c_data = 0;
    i2c_data = val;
    /* If Rx queue not full, put this data inside */
    if (!u_rrq_isFull(_s_i2cSlvRxQid))
    {
        u_rrq_put(_s_i2cSlvRxQid, &i2c_data, 1);
        LOG_DBG("I2C Slave read: %x", i2c_data);
    }
    return 0;
}

int sfh_read_processed(struct i2c_slave_config *config, uint8_t *val)
{
    uint8_t i2c_data = 0;
    if (!u_rrq_isEmpty(_s_i2cSlvTxQid))
    {
        u_rrq_get(_s_i2cSlvTxQid, &i2c_data, 1);
        *val = i2c_data;
        LOG_DBG("I2C Slave write: %x", i2c_data);
    }
    /* Tx queue is empty, but cannot NAK. Send 0xFF */
    else
    {
        *val = 0xFF;
        LOG_DBG("I2C Slave write: 0xFF");
    }
    return 0;
}

int sfh_stop(struct i2c_slave_config *config)
{
    app_sfh_Rx();
    return 0;
}

void app_sfh_init(void)
{
    _s_i2cSlvTxQid = u_rrq_setup(_s_i2cSlvTx, sizeof(_s_i2cSlvTx), 0);
    _s_i2cSlvRxQid = u_rrq_setup(_s_i2cSlvRx, sizeof(_s_i2cSlvRx), 0);

    u_rrq_reset(_s_i2cSlvTxQid);
    u_rrq_reset(_s_i2cSlvRxQid);

    i2c_hub_slave_register(SFH_I2C_PORT, &sfh_config);
}

void app_sfh_Rx(void)
{
    uint16_t length = 0;
    uint8_t isRead = 0;
    uint8_t addr = 0;
    uint16_t data = 0;
    length = u_rrq_bytesInQueue(_s_i2cSlvRxQid);

    if (length > APP_SCH_PKG_LEN)
    {
        uint8_t dropBuffer[64];
        u_rrq_get(_s_i2cSlvRxQid, &dropBuffer, length - APP_SCH_PKG_LEN); // delete invalid data
    }

    u_rrq_get(_s_i2cSlvRxQid, &schRxPkg, APP_SCH_PKG_LEN);
    LOG_DBG("app_sfh_Rx address:%2X isRead:%d data:%4X ", schRxPkg.f.addr, schRxPkg.f.isRead, schRxPkg.f.data.u16data);
    addr = schRxPkg.f.addr;
    isRead = schRxPkg.f.isRead;
    data = schRxPkg.f.data.u16data;
    int id = app_sfh_findTableId(addr);
    app_sfh_handler_table[id].pfnHandler(isRead, data);
}

void app_sfh_readTx(uint8_t addr)
{
    LOG_DBG("addr 0x%02X reads data %04X ", addr, sfhReg[addr]);
    schTxPkg.f.addr = addr;
    schTxPkg.f.data.u16data = sfhReg[addr];
    schTxPkg.f.isRead = 1;
    u_rrq_put(_s_i2cSlvTxQid, &schTxPkg, 4);
}

void app_sfh_writeTx(uint8_t addr)
{
    LOG_DBG("addr 0x%02X writes data %04X success", addr, sfhReg[addr]);
    schTxPkg.f.addr = addr;
    schTxPkg.f.data.u16data = sfhReg[addr];
    schTxPkg.f.isRead = 0;
    u_rrq_put(_s_i2cSlvTxQid, &schTxPkg, 4);
}

int app_sfh_findTableId(uint8_t addr)
{
    int id = 0;
    for (int i = 0; i < 256; i++)
    {
        if (app_sfh_handler_table[i].ui8Addr == addr)
        {
            id = i;
            break;
        }
    }
    return id;
}

void app_sfh_testHandler(uint8_t isRead, uint16_t data)
{
    LOG_DBG("Enter app_sfh_testHandler ");
    if (isRead)
    {
        app_sfh_readTx(0x58);
    }
    else
    {
        sfhReg[0x58] = data;
        app_sfh_writeTx(0x58);
    }
}

void app_sfh_reservedHandler(uint8_t isRead, uint16_t data)
{
    LOG_DBG("Enter app_sfh_reservedHandler ");
}

void app_sfh_lidSwitchHandler(uint8_t isRead, uint16_t data)
{
    if (isRead)
    {
        ACPI_NotifyHost(ACPI_SCI_LID_CLOSE);
        g_Lid_Status = 1;
        // LOGSFH("app_sfh_lidSwitchHandler val %X ", g_Lid_Status);
    }
    else if (!isRead)
    {
        ACPI_NotifyHost(ACPI_SCI_LID_OPEN);
        g_Lid_Status = 0;
        // LOGSFH("app_sfh_lidSwitchHandler val %X ", g_Lid_Status);
    }
}

void app_sfh_gpioExpanderHandler(uint8_t isRead, uint16_t data)
{
    LOG_DBG("Enter app_sfh_gpioExpanderHandler");
    uint8_t mask = 0;
    uint8_t value = 0;
    if (isRead)
    {
        mask = data & 0xff;
        if (mask & 0x01)
        {
        	board_ioexp_AcpiHandler_IOExp0(isRead, 0, &value);
        }
        if (mask & 0x02)
        {
        	board_ioexp_AcpiHandler_IOExp1(isRead, 0, &value);
        }
        sfhReg[0xA0] = value&0xff;
        app_sfh_readTx(0xA0);
    }
    else
    {
        mask = data & 0xff;
        value = (data >> 8) & 0xff;
        if (mask & 0x01)
        {
        	board_ioexp_AcpiHandler_IOExp0(isRead, 0, &value);
        }
        if (mask & 0x02)
        {
        	board_ioexp_AcpiHandler_IOExp1(isRead, 0, &value);
        }
    }
}