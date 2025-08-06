/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "dev_mpc.h"
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <assert.h>
#include <logging/log.h>
#include "board_config.h"
#include <stdarg.h>
#include <dev_utility.h>
#include <i2c_hub.h>
#include <board_id.h>

LOG_MODULE_REGISTER(mpc, CONFIG_MPC_LOG_LEVEL);

#ifndef MPC_I2C_ADDRESS
#define MPC_I2C_ADDRESS      0x37
#endif

uint8_t mpcDev = I2C_2;
static bool    _s_forceWriteFlag = false;
static uint32_t _s_tmp_isstring = 0;
static FRAME_BUF_MPC_32BIT _s_frameUser;
static FRAME_BUF_MPC_32BIT _s_frameWorkCopy;
static FRAME_BUF_MPC_32BIT _s_frameFlushed;
static bool  _s_enable_mpc = true; /* used to global enable or disable MPC */
/* mpc event */
static struct k_work_poll mpc_work;
static struct k_poll_event mpc_work_event;
static struct k_poll_signal mpc_work_signal;

static uint8_t _s_digMap[16] = {
	0x00, // 0
	0x01, // 1
	0x02, // 2
	0x03, // 3
	0x04, // 4
	0x05, // 5
	0x06, // 6
	0x07, // 7
	0x08, // 8
	0x09, // 9
	0x0A, // A
	0x0B, // B
	0x0C, // C
	0x0D, // D
	0x0E, // E
	0x0F  // F
};

/**
 * _mpc_regAccess
 *
 * @param [in]   isRead;     0 - to write, 1 - to read
 * @param [in]  slvAddr;     I2C address
 * @param [in]      reg;     registers  offset
 * @param [in]     pBuf;     data buffer pointer
 * @param [in]      len;     data length/register width
 * @return 0 If successful.
 * @return -EIO General input / output error.
 *
 * @note
 *  I2C read and write to the MPC module
 */
static uint32_t _mpc_regAccess(bool isRead, uint8_t slvAddr, uint8_t reg, void * pBuf, uint32_t len)
{
	uint8_t retry = 1;
	uint32_t ret = 0;

	while (retry) {
		retry --;
		ret = 0;
		if (isRead) {
			ret = i2c_hub_burst_read(mpcDev, slvAddr, reg, pBuf, len);
			if (ret != 0)
				continue;
		} else {
			ret = i2c_hub_burst_write(mpcDev, slvAddr, reg, pBuf, len);
		}
#if (CONFIG_LOG)
		LOG_CLEARBUF;
		for ( uint32_t i = 0; i < len; i++ ) {
			LOG_APPEND(" %02X", *((uint8_t *)pBuf + i));
		}
		LOG_DBG("Access MPC %s slv%02X [%02X], ret %d, data(%d)%s", isRead ? "R" : "W", slvAddr, reg, ret, len, LOG_BUF);
#endif
		if (ret == 0)
			return ret;
	}
	if (!retry) {
		LOG_ERR("[!!Fatal error!!] on %s MPC slv%02X [%02X], ret %d", isRead ? "R" : "W", slvAddr, reg, ret);
		_s_forceWriteFlag = true;
	}
	return ret;
}

/**
 * _mpc_setData
 *
 * @param [in]   	slv;     I2C address
 * @param [in]     data;     set data
 *
 * @note
 *  set data to mpc
 */
static void _mpc_setData(uint8_t slv, uint64_t data)
{
	 _mpc_regAccess(0, slv, DEV_MPC_POSTCODE_REG, (uint8_t *) &data, 8);
}

/**
 * _mpc_stringOn
 *
 * @param [in]   	slv;     I2C address
 *
 * @note
 *  enable the string mode for mpc
 */
static void _mpc_stringOn(uint8_t slv)
{
	  uint8_t w_data =1;
		_mpc_regAccess(0, slv, DEV_MPC_DISPLAY_MODE_REG, (uint8_t *) &w_data, 1);
}

/**
 * _mpc_stringOff
 *
 * @param [in]   	slv;     I2C address
 *
 * @note
 *  disable the string mode for mpc
 */
static void _mpc_stringOff(uint8_t slv)
{
	 uint8_t w_data =0;
	 _mpc_regAccess(0, slv, DEV_MPC_DISPLAY_MODE_REG, (uint8_t *) &w_data, 1);
}

/**
 * _mpc_turnOn
 *
 * @param [in]   	   slv;     I2C address
 * @param [in]  brightness;     NA
 * @param [in]   	 limit;     NA
 *
 * @note
 *  turn on the MPC
 */
static void _mpc_turnOn(uint8_t slv, uint8_t brightness, uint8_t limit)
{
  uint8_t u8val = 0; 
  _mpc_regAccess(0, slv, DEV_MPC_DIGIT_CTRL_REG, (uint8_t *) &u8val, 1);
}

/**
 * _mpc_turnOff
 *
 * @param [in]   	   slv;     I2C address
 *
 * @note
 *  turn off the MPC
 */
static void _mpc_turnOff(uint8_t slv)
{
	uint8_t u8val = 0xff; 
	_mpc_regAccess(0, slv, DEV_MPC_DIGIT_CTRL_REG, (uint8_t *) &u8val, 1);
}

/**
 * _mpc_setlength
 *
 * @param [in]   	   slv;     I2C address
 * @param [in]   	   len;     set the data length
 *
 * @note
 *  set the data length of the MPC
 */
static void _mpc_setlength(uint8_t slv,uint8_t len)
{
	uint8_t u8val = len; 
	_mpc_regAccess(0, slv, DEV_MPC_DATALENGH_REG, (uint8_t *) &u8val, 1);
}

/**
 * _mpc_setboardid
 *
 * @param [in]   	   slv;     I2C address
 *
 * @note
 *  set the board id to the MPC
 */
static void _mpc_setboardid(uint8_t slv)
{
	uint8_t u8val = brdId();
	_mpc_regAccess(0, slv, DEV_MPC_BOARDID_REG, (uint8_t *) &u8val, 1);
}

/**
 * _mpc_setEcVersion
 *
 * @param [in]   	   slv;     I2C address
 * @param [in]     version;     version pointer
 *
 * @note
 *  set the ec version to the MPC
 */
static void _mpc_setEcVersion(uint8_t slv, uint8_t* version)
{
	_mpc_regAccess(0, slv, DEV_MPC_EC_VERSION_REG, (uint8_t *) version, 5);
}

/**
 * _mpc_setPd0Version
 *
 * @param [in]   	   slv;     I2C address
 * @param [in]     version;     version pointer
 *
 * @note
 *  set the pd0 version to the MPC
 */
static void _mpc_setPd0Version(uint8_t slv, uint8_t* version)
{
	_mpc_regAccess(0, slv, DEV_MPC_PD0_VERSION_REG, (uint8_t *) version, 3);
}

/**
 * _mpc_setPd1Version
 *
 * @param [in]   	   slv;     I2C address
 * @param [in]     version;     version pointer
 *
 * @note
 *  set the pd1 version to the MPC
 */
static void _mpc_setPd1Version(uint8_t slv, uint8_t* version)
{
	_mpc_regAccess(0, slv, DEV_MPC_PD1_VERSION_REG, (uint8_t *) version, 3);
}

/**
 * _mpc_setMac
 *
 * @param [in]   	   slv;     I2C address
 * @param [in]         mac;     Mac address
 * @param [in]         len;     Mac address length
 *
 * @note
 *  set the mac address version to the MPC
 */
static void _mpc_setMac(uint8_t slv, uint8_t* mac, uint8_t len)
{
	_mpc_regAccess(0, slv, DEV_MPC_MAC_REG, (uint8_t *) mac, len);
}

/**
 * _mpc_setPd1Version
 *
 * @param [in]   	   slv;     I2C address
 * @param [in]         mac;     bios version
 * @param [in]         len;     bios version length
 *
 * @note
 *  set the bios version to the MPC
 */
static void _mpc_setBver(uint8_t slv, uint8_t* ver, uint8_t len)
{
	_mpc_regAccess(0, slv, DEV_MPC_BVER_REG, (uint8_t *) ver, len);
}

/**
 * _mpc_render
 *
 * @note
 *  update mpc state machine
 */
static void _mpc_render (void)
{
	bool forceWrite = false;
	bool onOff = false;
	int key = irq_lock();
	memcpy(&_s_frameWorkCopy, &_s_frameUser, sizeof(FRAME_BUF_MPC_32BIT));
	if (_s_forceWriteFlag) {
		forceWrite = true;
		_s_forceWriteFlag = false;
	}

	irq_unlock(key);
	uint8_t u8tmp;

	/*
	 * On/Off
	 */
  if (forceWrite) {
		forceWrite = true;
		if(_s_frameUser.OnOrOff) {
			_mpc_turnOn(MPC_I2C_ADDRESS, u8tmp, 3);
		}
		else {
			_mpc_turnOff(MPC_I2C_ADDRESS);
		}
		onOff = true;
	}
	
	if (!_s_enable_mpc)
		return;

	/*
	 * data
	 */
	uint64_t datahigh = (uint64_t)_s_frameUser.rawHigh << 32;
	uint64_t datalow = _s_frameUser.rawLow;
	uint64_t data = datahigh + datalow;
	LOG_DBG("_mpc_render rawLow %x", _s_frameUser.rawLow);
	LOG_DBG("_mpc_render rawHigh%x", _s_frameUser.rawHigh);
	if(_s_tmp_isstring !=_s_frameUser.isstring) {
		_s_tmp_isstring = _s_frameUser.isstring;
		if(_s_tmp_isstring) {
			_mpc_stringOn(MPC_I2C_ADDRESS);
		}
		else {
			_mpc_stringOff(MPC_I2C_ADDRESS);
		}
		onOff = true;
	}

	if (onOff) {
		k_msleep(1);
	}
	
	_mpc_setData(MPC_I2C_ADDRESS, data);
	memcpy(&_s_frameFlushed, &_s_frameWorkCopy, sizeof(FRAME_BUF_MPC_32BIT));
}

/**
 * _mpc_timerCallback
 *
 * @note
 * mpc timer callback
 */
static void _mpc_timerCallback (struct k_timer *timer)
{
	k_poll_signal_raise(&mpc_work_signal, 1);
}

K_TIMER_DEFINE(mpc_timer,_mpc_timerCallback,NULL);
/**
 * _MPC_eventCallback
 *
 * @note
 *  mpc event callback
 */
static void _MPC_eventCallback (struct k_work *w)
{
	if (mpc_work_signal.result) {
		_mpc_render();
	}
	mpc_work_event.state = K_POLL_STATE_NOT_READY;
	mpc_work_signal.signaled = 0;
	k_work_poll_submit(
		&mpc_work,
		&mpc_work_event, 1,
		K_FOREVER);
}

/***************************************
 *
 * MPC 32-bit mode
 *
 ***************************************/

/**
 * dev_mpc_init
 *
 * @param [in]   	   i2cPort;     I2C port
 *
 * @note
 *  init the mpc module
 */
void dev_mpc_init(uint8_t i2cPort)
{
	mpcDev = i2cPort;
	memset(&_s_frameUser, 0, sizeof(FRAME_BUF_MPC_32BIT));
	memset(&_s_frameWorkCopy, 0, sizeof(FRAME_BUF_MPC_32BIT));
	memset(&_s_frameFlushed, 0, sizeof(FRAME_BUF_MPC_32BIT));

	_s_frameUser.brightnessAll = 16;
	_s_frameUser.brightnessHalf = 8;

	k_poll_signal_init(&mpc_work_signal);
	k_poll_event_init(&mpc_work_event,
					  K_POLL_TYPE_SIGNAL,
					  K_POLL_MODE_NOTIFY_ONLY,
					  &mpc_work_signal);
	k_work_poll_init(&mpc_work, _MPC_eventCallback);
	k_work_poll_submit(
		&mpc_work,
		&mpc_work_event, 1,
		K_FOREVER);
	k_timer_start(&mpc_timer,K_MSEC(500),K_MSEC(500));
	_mpc_setlength(MPC_I2C_ADDRESS, 8);
	_mpc_setboardid(MPC_I2C_ADDRESS);
}

/**
 * dev_mpc_setVersion
 *
 * @param [in]   	    ecVer;     EC version
 * @param [in]   	   pd0Ver;     PD0 version
 * @param [in]   	   pd1Ver;     PD1 version
 *
 * @note
 *  report EC and PD version to MPC
 */
void dev_mpc_setEcVersion(uint8_t* ecVer, uint8_t* pd0Ver, uint8_t* pd1Ver)
{
	_mpc_setEcVersion(MPC_I2C_ADDRESS, ecVer);
	_mpc_setPd0Version(MPC_I2C_ADDRESS, pd0Ver);
	_mpc_setPd1Version(MPC_I2C_ADDRESS, pd1Ver);
}

/**
 * dev_mpc_setBiosVersion
 *
 * @param [in]   	    biosVer;     Bios version
 * @param [in]   	     length;     ver length
 *
 * @note
 *  report bios version to MPC
 */
void dev_mpc_setBiosVersion(uint8_t* biosVer, uint8_t length)
{
	_mpc_setBver(MPC_I2C_ADDRESS, biosVer, length);
}

/**
 * dev_mpc_setMacVersion
 *
 * @param [in]   	     macVer;     Mac address version
 * @param [in]   	     length;     ver length
 *
 * @note
 *  report mac address to MPC
 */
void dev_mpc_setMacVersion(uint8_t* macVer, uint8_t length)
{
	_mpc_setMac(MPC_I2C_ADDRESS, macVer, length);
}

/**
 * dev_mpc_32bit_reset
 *
 * @note
 *  reset the mpc module
 */
void dev_mpc_32bit_reset(void)
{
	
	int key = irq_lock();
	/*
	 * Reset 7-Seg LED to "0.0.0.0.0.0.0.0."
	 */
	_s_frameUser.scanLimit = 8;
	_s_frameUser.DPs = 0xFF;
	_s_frameUser.rawLow  = 0; // 00000000
	_s_frameUser.rawHigh = 0; // 00000000

	irq_unlock(key);
	k_poll_signal_raise(&mpc_work_signal, 1);
}

/**
 * dev_mpc_32bit_turnOn
 *
 * @param [in]   	   brightness;     NA
 *
 * @note
 *  turn on the mpc postcode module
 */
void dev_mpc_32bit_turnOn(uint8_t brightness)
{
	
	int key = irq_lock();
    _s_frameUser.OnOrOff = true;
	_s_forceWriteFlag = true;
	_s_enable_mpc = true;

	irq_unlock(key);
}

/**
 * dev_mpc_32bit_turnOff
 *
 * @note
 *  turn off the mpc postcode module
 */
void dev_mpc_32bit_turnOff(void)
{
	int key = irq_lock();
	 _s_frameUser.OnOrOff = false;
	_s_forceWriteFlag = true;
	_s_enable_mpc = false;

	irq_unlock(key);
	k_poll_signal_raise(&mpc_work_signal, 1);
}

/**
 * dev_mpc_32bit_postcode
 *
 * @param [in]   	   pc;     postcode
 * @param [in]   	   dp;     display
 * @param [in]      limit;     limit
 *
 * @note
 *  show the input postcode number
 */
void dev_mpc_32bit_postcode(uint32_t pc, uint8_t dp, uint8_t limit)
{
	LOG_DBG("dev_mpc_32bit_postcode data %08x", pc);
	uint64_t rawData = 0;

	int key = irq_lock();
	
	for (uint8_t i = 0; i < 8; i++) {
		rawData |= (((uint64_t)_s_digMap[((pc >> (i * 4)) & 0x0F)]) << (i * 8));
	}

	_s_frameUser.scanLimit = limit;
	_s_frameUser.rawLow = (rawData & 0xFFFFFFFF);
	_s_frameUser.rawHigh = ((rawData >> 32) & 0xFFFFFFFF);
	_s_frameUser.DPs = dp;
	_s_frameUser.isstring = 0;

	irq_unlock(key);
	// There is a problem, the ESP32 chip can't handle postcode quickly.
	// k_poll_signal_raise(&mpc_work_signal, 1);
}

/**
 * dev_mpc_32bit_scanLimit
 *
 * @param [in]      limit;     limit
 *
 * @note:
 * 32-bit scan limit
 * limit 0~8
 *       0 - turn off all LEDs
 *       1 - only turn on the lowest LED.
 *       ... ...
 *       8 - turn on all LED
 */
void dev_mpc_32bit_scanLimit(uint8_t limit)
{
	_s_frameUser.scanLimit = limit;

	k_poll_signal_raise(&mpc_work_signal, 1);
}

/**
 * dev_mpc_32bit_DPs
 *
 * @param [in]      turnOnBits;     bits to turn on
 *
 * @note:
 * For example turnOnBits:
 *    c8bit(1100, 0101) -> [X.X.X X X X.X X.]
 *    c8bit(1111, 1111) -> all DPs on
 *    c8bit(0000, 0000) -> all DPs off
 */
void dev_mpc_32bit_DPs(uint8_t turnOnBits)
{
	_s_frameUser.DPs = turnOnBits;

	k_poll_signal_raise(&mpc_work_signal, 1);
}

/**
 * dev_mpc_show
 *
 * @param [in]        rawH;     raw data high
 * @param [in]        rawL;     raw data low
 * @param [in]          dp;     display
 * @param [in]       limit;     limit
 * @param [in]  forceWrite;     ture is force
 * @param [in]    isstring;     is string
 *
 * @note
 *  mpc to show the value
 */
void dev_mpc_show(uint32_t rawH, uint32_t rawL, uint8_t dp, uint8_t limit, bool forceWrite,uint8_t isstring)
{
	int key = irq_lock();
	_s_frameUser.scanLimit = limit;
	_s_frameUser.rawLow = rawL;
	_s_frameUser.rawHigh = rawH;
	_s_frameUser.DPs = dp;
	_s_frameUser.isstring = isstring;
	if (forceWrite)
		_s_forceWriteFlag = true;

	irq_unlock(key);
}

/**
 * dev_mpc_print
 *
 * @note
 *  mpc to show the chart
 */
bool dev_mpc_print(const char * format, ...)
{
  va_list aptr;
  int strl;
  char buf[20];

	if (NULL == format)
		return false;

  va_start(aptr, format);
  strl = vsnprintk(buf, sizeof(buf), format, aptr);
  va_end(aptr);

  if (strl < 0)
    return false;

  assert (strl < sizeof(buf));

  uint8_t led = 8;
  uint8_t dp = 0;
  uint8_t encode = 0;
  uint64_t framebuf = 0ull;
  bool isDot;
  for (uint8_t idx = 0; idx < strl && 0 != led; idx++) {
    isDot = false;

    char c = buf[idx];
	  encode = c;
		
		led --;
    framebuf |= ((uint64_t) encode) << (8 * led);
  
  }

  uint32_t rawH = (uint32_t)(framebuf >> 32);
  uint32_t rawL = (uint32_t)(framebuf & 0xFFFFFFFFul);
  dev_mpc_show(rawH, rawL, dp, 8, false,1);

  return true;
}


/**
 * dev_mpc_set_sts
 *
 * @note
 *  set MPC global enable and disable status
 */
void dev_mpc_set_sts(bool status)
{
	/* this flag only inhibits rander */
	_s_enable_mpc = status;
}

/**
 * dev_mpc_set_sts
 *
 * @note
 *  get MPC global enable and disable status
 */
bool dev_mpc_get_sts(void)
{
	return _s_enable_mpc;
}


