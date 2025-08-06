/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <sys/crc.h>
#include <power/reboot.h>
#include "f_nv_options.h"
#include "f_bram.h"
#include "gpio_ec.h"
#include "board_config.h"
#include <logging/log.h>

LOG_MODULE_REGISTER(f_nv_options, CONFIG_NVOPTIONS_LOG_LEVEL);

#ifndef LOG_NVRAM
#define LOG_NVRAM                (1)
#endif

#if (LOG_NVRAM)
#define LOGNVRAM(frmt, ...)      LOG_INF("[NV_RAM]   "frmt, ##__VA_ARGS__)
#else
#define LOGNVRAM(frmt, ...)      while(0){}
#endif

static struct k_work_poll  f_nv_options_work;
static struct k_poll_event f_nv_options_work_event;
static struct k_poll_signal f_nv_options_work_signal;

/*
 * The runtime NV space copy is at BRAM
 */
EC_NV_OPTIONS * g_ptrNvSpace = (EC_NV_OPTIONS *)(0x4000A800+0x10);
static uint8_t  _s_activeBlock   = 0; 
static uint32_t _s_blkLocation[] = {0x0E00, 0x0F00}; // to adapt at minimum 4K-Byte ROM
extern bool g_ecResetAfterSetOptions;



#define NV_RAM_BLK_NUM               (sizeof(_s_blkLocation) / sizeof(uint32_t))
#define FIELD_OFFSET(field)         ((uint32_t)&(((EC_NV_OPTIONS *)0)->f.field))


uint8_t g_bytes256[256];  // for CRC8 table


/**
 * f_nv_options_NvStorageAccess
 * 
 * @param [in]   isRead;     0 - to write, 1 - to read
 * @param [in]   offset;     registers' offset 
 * @param [in]     pBuf;     a buffer pointer for data in/out
 * @param [in]      len;     data length/register width
 * @return 0 If successful.
 * @return -EIO General input / output error.
 *
 * @note
 * This routine provides an uniform interface for other componment to access
 * none-volatile storage on the board. It could be SPI or I2C flash rom
 *
 * The NV storage is on 24LC128 (EEPROM Memory IC 128Kb (16K x 8) I2C 400kHz)
 *   - The first 256+32 bytes are allocated for Board ID
 *   - EC NV Options are at 0x3E00, 0x3F00
 */
int f_nv_options_NvStorageAccess(bool isRead, uint16_t offset, void * pBuf, uint32_t len)
{
	int ret;
    if (isRead) {
    	ret = eeprom_read_block(offset,len,pBuf);
    } else {
    	ret = eeprom_write_block(offset, len, pBuf);
    }
    return ret;
}

/**
 * _nvram_loadDefault 
 *
 * @param [in]   buf;     nvram load buf
 *
 * @note
 *  load the default setting to nvram
 */
static void _nvram_loadDefault (EC_NV_OPTIONS * buf)
{
	memset(buf, 0x00, sizeof(EC_NV_OPTIONS));

	/*
	 * for fixed fields
	 */
	buf->f.magic = NV_OPTIONS_MAGIC;
	buf->f.length = FIELD_OFFSET(magic);

	buf->f.crc8_alg0 = 0xFF;
	buf->f.crc8_alg1 = 0xFF;
	buf->f.reserved  = 0xFF;
	buf->f.hasUpdate = 1;
	/*
	 * platform specific fields
	 */
	SET_NV_OPTIONS_TO_DEFAULT;
}

/**
 * _nvram_loadDefault 
 *
 * @param [in]   buf;     nvram check buf
 *
 * @return 0 If successful.
 * @return -EIO General input / output error.
 * @note
 *  check the crc for nvram
 */
static bool _nvram_checkCrc (EC_NV_OPTIONS * buf)
{
	LOG_DBG("_nvram_checkCrc");
	if (buf->f.magic != NV_OPTIONS_MAGIC) {
		LOG_DBG("buf->f.magic != NV_OPTIONS_MAGIC");
		return false;
	}
	if (buf->f.length != FIELD_OFFSET(magic)) {
		return false;
	}

	U_CRC8_CONTEXT crc8Handle;
	uint8_t result;
	crc8Handle.pCrcTable = &g_bytes256[0];

	/*
	 * ALG0 - U_CRC8_ALG_WCDMA
	 */
	crc8Handle.alg = U_CRC8_ALG_WCDMA;

	u_crc8_makeTable(crc8Handle.alg, crc8Handle.pCrcTable, 256);
	u_crc8_init(&crc8Handle);

	for (uint32_t i = 0; i < buf->f.length; i++) {
		u_crc8_push(&crc8Handle, ((uint8_t *)g_ptrNvSpace)[i]);
	}
	result = u_crc8_finsh(&crc8Handle);

	if (result != buf->f.crc8_alg0) {
		LOG_DBG("result != buf->f.crc8_alg0");
		return false;
	}

	/*
	 * ALG1 - U_CRC8_ALG_EBU
	 */
	crc8Handle.alg = U_CRC8_ALG_EBU;

	u_crc8_makeTable(crc8Handle.alg, crc8Handle.pCrcTable, 256);
	u_crc8_init(&crc8Handle);

	for (uint32_t i = 0; i < buf->f.length; i++) {
		u_crc8_push(&crc8Handle, ((uint8_t *)g_ptrNvSpace)[i]);
	}
	result = u_crc8_finsh(&crc8Handle);

	if (result != buf->f.crc8_alg1) {
		return false;
	}

	return true;
}

/**
 * _nvram_updateCrc
 *
 * @param [in]   buf;     nvram check buf
 *
 * @return 0 If successful.
 * @return -EIO General input / output error.
 * @note
 *  update the crc for nvram
 */
static bool _nvram_updateCrc (EC_NV_OPTIONS * buf)
{
	assert(buf->f.magic == NV_OPTIONS_MAGIC);
	assert(buf->f.length == FIELD_OFFSET(magic));

	U_CRC8_CONTEXT crc8Handle;
	crc8Handle.pCrcTable = &g_bytes256[0];

	/*
	 * ALG0 - U_CRC8_ALG_WCDMA
	 */
	crc8Handle.alg = U_CRC8_ALG_WCDMA;

	u_crc8_makeTable(crc8Handle.alg, crc8Handle.pCrcTable, 256);
	u_crc8_init(&crc8Handle);

	for (uint32_t i = 0; i < buf->f.length; i++) {
		u_crc8_push(&crc8Handle, ((uint8_t *)g_ptrNvSpace)[i]);
	}
	buf->f.crc8_alg0 = u_crc8_finsh(&crc8Handle);

	/*
	 * ALG1 - U_CRC8_ALG_EBU
	 */
	crc8Handle.alg = U_CRC8_ALG_EBU;

	u_crc8_makeTable(crc8Handle.alg, crc8Handle.pCrcTable, 256);
	u_crc8_init(&crc8Handle);

	for (uint32_t i = 0; i < buf->f.length; i++) {
		u_crc8_push(&crc8Handle, ((uint8_t *)g_ptrNvSpace)[i]);
	}
	buf->f.crc8_alg1 = u_crc8_finsh(&crc8Handle);

	return true;
}

/**
 * _f_nv_options_eventCallback 
 *
 * @note
 *  nv option- event callback function
 */
static void _f_nv_options_eventCallback (struct k_work *w)
{
	if (f_nv_options_work_signal.result) {
		f_nv_options_save();
	}
	f_nv_options_work_event.state = K_POLL_STATE_NOT_READY;
	f_nv_options_work_signal.signaled = 0;
	k_work_poll_submit(
		&f_nv_options_work,
		&f_nv_options_work_event, 1,
		K_FOREVER);
}

/**
 * f_sync_nvoption 
 *
 * @note
 *  to trigger nv option save 
 */
static void f_sync_nvoption (struct k_timer *timer) 
{
	k_poll_signal_raise(&f_nv_options_work_signal, 1);
}

K_TIMER_DEFINE(nvoption_timer,f_sync_nvoption,NULL);

/**
 * f_nv_options_init
 *
 * @return 0 If successful.
 * @return -EIO General input / output error.
 *
 * @note
 *  The necessary setups before all tasks start.
 */
bool f_nv_options_init(void)
{
	LOG_DBG("f_nv_options_init");

	k_poll_signal_init(&f_nv_options_work_signal);
	k_poll_event_init(&f_nv_options_work_event,
					  K_POLL_TYPE_SIGNAL,
					  K_POLL_MODE_NOTIFY_ONLY,
					  &f_nv_options_work_signal);
	k_work_poll_init(&f_nv_options_work, _f_nv_options_eventCallback);
	k_work_poll_submit(&f_nv_options_work,
					   &f_nv_options_work_event, 1,
					   K_FOREVER);
	k_timer_start(&nvoption_timer,K_MSEC(1000),K_MSEC(1000));
	return f_nv_options_load();
}

/**
 * f_nv_options_load
 *
 * @return 0 If successful.
 * @return -EIO General input / output error.
 *
 * @note
 *  The necessary setups before all tasks start.
 */
bool f_nv_options_load(void)
{
	uint8_t blk = _s_activeBlock;
	bool isSuccess = false;

	LOG_DBG("Load options  from BRAM");
	/*
	 * The last field 'hasUpdate' should not exceed the pre-allocated space
	 */
	assert(FIELD_OFFSET(hasUpdate) <= (NV_OPTIONS_SIZE - 1));

	/*
	 * Try to load from bram
	 */
	if (F_BRAM_VCI_BOOT_SIGNATURE == f_bram_bootReason()) {
		// bram can hold valid options only if it resumes from VCI
		if (_nvram_checkCrc(g_ptrNvSpace)) {
			g_ptrNvSpace->f.hasUpdate = 0;	// ensure hasUpdate = 0
			isSuccess = true;
			LOGNVRAM("Load options success from BRAM");
		}
	}

	/*
	 * Try to load from 24LC128
	 */
	if (!isSuccess) {
		for (uint8_t i = 0; i < NV_RAM_BLK_NUM; i++, blk = (blk + 1) % NV_RAM_BLK_NUM) {
			/*
			 * 1. load this block from EEPROM to g_ptrNvSpace
			 */
			int ret = f_nv_options_NvStorageAccess(1, _s_blkLocation[blk], g_ptrNvSpace, NV_OPTIONS_SIZE);
			if (ret != 0) {
				LOG_ERR("Read from eeprom failed");
				}
			/*
			 * 2. check data integrity
			 */
			if (_nvram_checkCrc(g_ptrNvSpace)) {
				_s_activeBlock = blk;
				g_ptrNvSpace->f.hasUpdate = 0;	// ensure hasUpdate = 0
				isSuccess = true;
				LOGNVRAM("Load options success from EEPROM 0x%04X", _s_blkLocation[blk]);
				break;
			}
		}
	}

	/*
	 * If all of above trials are failed, load the default
	 */
	if (!isSuccess) {
		_s_activeBlock = 0;

		LOGNVRAM("Load default NV options");

		_nvram_loadDefault(g_ptrNvSpace);
		// _nvram_updateCrc(g_ptrNvSpace); // No need to set CRC here,
		                                   // It will be calculated later before save to EEPROM.
		g_ptrNvSpace->f.hasUpdate = 1;     /* Ensure hasUpdate = 1 */
		isSuccess = true;
	}

	return 0;
}

/**
 * f_nv_options_save
 *
 * @return 0 If successful.
 * @return -EIO General input / output error.
 *
 * @note
 *  Call it when nvram data need to save after restart.
 */
bool f_nv_options_save(void)
{
	assert (g_ptrNvSpace->f.magic == NV_OPTIONS_MAGIC);
	assert (g_ptrNvSpace->f.length == FIELD_OFFSET(magic));
	if (!g_ptrNvSpace->f.hasUpdate) {
		return true;
	}
	LOG_DBG("f_nv_options_save");

	uint32_t emptyWord = 0xFFFFFFFF;

	/*
	 * Srite to _s_activeBlock, eraze other blocks
	 * Start from next one of current active block
	 */
	uint8_t blk = (_s_activeBlock + 1) % NV_RAM_BLK_NUM;
	_s_activeBlock = blk;

	//md_mutex_w_lock(&g_nvRwLock);

	/* save block to EEPROM */
	_nvram_updateCrc(g_ptrNvSpace);
	int ret = f_nv_options_NvStorageAccess(0, _s_blkLocation[blk], g_ptrNvSpace, NV_OPTIONS_SIZE);
	LOGNVRAM("Save NV options to EEPROM 0x%04X, ret = %d", _s_blkLocation[blk], ret);
	/* clear hasUpdate flag */
	g_ptrNvSpace->f.hasUpdate = 0;

	//md_mutex_w_unlock(&g_nvRwLock);

	blk = (blk + 1) % NV_RAM_BLK_NUM;
	for (uint8_t i = 0; i < NV_RAM_BLK_NUM - 1; i++, blk = (blk + 1) % NV_RAM_BLK_NUM) {
		/*
		 * eraze block by clear its magic word
		 */
		ret = f_nv_options_NvStorageAccess(0, _s_blkLocation[blk] + FIELD_OFFSET(magic), &emptyWord, 4);
		LOGNVRAM("Clear NV block EEPROM 0x%04X, ret = %d", _s_blkLocation[blk], ret);
	}

	LOG_DBG("f_nv_options_save done");
	if (g_ecResetAfterSetOptions)
	{
		g_ecResetAfterSetOptions = false;
		
		/* G3 system reset Bios ROM */
		gpio_write_pin(EC_SLP_S5_N, 0);
		gpio_write_pin(EC_SLP_S3_S0A3_N, 0);
		gpio_write_pin(PM_RSMRST, 0);
		k_busy_wait(10000);
		gpio_write_pin(EC_18ALW_EN, 0);
		k_busy_wait(10000);
		gpio_write_pin(EC_ALW_EN, 0);
		k_busy_wait(10000);
	}

	return true;
}

