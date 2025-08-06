/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "board_pwrSrc.h"
#include "board_smtbty.h"
#include "board_init.h"
#include "app_4cc.h"
#include "dev_isl9241.h"
#include "app_ucsi_tunnel.h"
#include "app_ccgx.h"
#include "app_usbc_task.h"
#include "board_id.h"
#include "app_pseq.h"
#include "board_config.h"
#include <logging/log.h>
#include "app_acpi.h"
#include "app_usbc_task.h"
#include "app_manOs.h"
#include "periphmgmt.h"

LOG_MODULE_REGISTER(pwrSrc, CONFIG_POWER_SOURCE_LOG_LEVEL);

/**************************** *
 *          Macro             *
 * ************************** */
#define BOARD_PWRSRC_PD_DEFAULT_CURRENT 2250   /* 2250mA */
#define BOARD_PWRSRC_PD_DEFAULT_VOLTAGE 20000  /* 20000mV */

/** ************************* *
 *     static valuable        *
 * ************************** */
static BOARD_PWR_SRC_TYPE _s_emMainPwrSource = BOARD_PWR_BTY;
static uint32_t _s_u32SysAcLimit = 0;
static uint32_t _s_u32SysVadpVoltage = 0;
static uint32_t _s_u32SysPowerMax = 0;     /* Watt of maximal system power */
static bool _s_updateAcRefFlag = 0;
/* task slp ready */
static uint8_t *task_pwrsrcSlpReady = NULL;
static bool PdAdapterFlag =0;
/* timer delay process for power source event triggered */
static struct k_timer g_pwrSrcDelay;


/** ************************* *
 *     global valuable        *
 * ************************** */
bool g_AcAdapterConnected = false;         /* debounced AC_POWER_PRSNT_ECn */
bool g_PdAdapterConnected = false;         /* debounced PD_SOURCE_ONn and PDO read from PD chip */
bool g_ChgAcOK = false;                    /* debounced CHG_ACOK */
bool g_pd_bootup_flag = false;

/* register the sem to give and take */
K_SEM_DEFINE(_s_statusChangeSem, 0, 1);

/**
 * @brief if AC or PD is the main power source
 *
 * @retval True if adapter connected.
 */
bool board_pwrSrc_isAdapterConnected (void)
{
	return (g_PdAdapterConnected | g_AcAdapterConnected);
}

/**
 * @brief if AC is the main power source
 *
 * @retval True if AC main power source
 */
bool board_pwrSrc_hasAcPowerSource(void)
{
	//LOG_WRN(" --> AC: %d; PD: %d; ACOK: %d", _isAcBrickConnected(), _isPdAdapterConnected(), g_ChgAcOK);

	/* Return true means at lease one of AC Brick or PD adapter had connected */
	return g_ChgAcOK;
}

/**
 * @brief return the charger AC limit
 *
 * @retval AC limit
 */
uint32_t board_pwrSrc_sysAcLimit(void)
{
	return _s_u32SysAcLimit;
}

/**
 * @brief return the system max power supply capability
 *
 * @retval max power suuply capability
 */
uint32_t board_pwrSrc_sysPwrMaxWatt(void)
{
	return _s_u32SysPowerMax;
}

/**
 * @brief return the system vadp voltage
 *
 * @retval vadp voltage
 */
uint32_t board_pwrSrc_sysVadpVoltage(void)
{
	return _s_u32SysVadpVoltage;
}

/**
 * @brief disable the PD sink path
 */
static void _PdAdapterDisable(void)
{
	/* Set EC_AC_PDn from default input to output mode */
	gpio_configure_pin(EC_AC_PD_N, GPIO_OUTPUT);
	/* EC_AC_PDn high AC adapter sourcing current */
	gpio_write_pin(EC_AC_PD_N, 1);
	PdAdapterFlag = 1;
	LOG_DBG("EC_AC_PD_1");
}

/**
 * @brief enable the PD sink path
 */
static void _PdAdapterEnable(void)
{
	/* Set EC_AC_PDn from default input to output mode */
	gpio_configure_pin(EC_AC_PD_N, GPIO_OUTPUT);
	/* EC_AC_PDn low PD adapter sourcing current */
	gpio_write_pin(EC_AC_PD_N, 0);
	PdAdapterFlag = 0;
	LOG_DBG("EC_AC_PD_0");
}

/**
 * @brief if the PD sink path gate is off
 *
 * @retval True if PD Gate off
 */
static bool _isPdAdapterGateOff(void)
{
	/* HIGH means PD Adapter is gated off */
	return PdAdapterFlag;
}

/**
 * @brief board power source change event (for example AC plugin battery unplug)
 */
void board_pwrSrcEvent(void)
{
	k_sem_give(&_s_statusChangeSem);

	/* sleep is not allowed after give sem */
	if (task_pwrsrcSlpReady != NULL)
		*task_pwrsrcSlpReady &= ~BIT(0);
}

/**
 * @brief board power source init during EC power on
 */
void board_pwrSrc_powerOnReset(void)
{
	/** *** GPIOs to variables mapping ***
	 * INPUT to EC:
	 *   BAT_IN#             -> g_batPresentFlag
	 *   CHG_ACOK            -> g_ChgAcOK
	 *   AC_POWER_PRSNT_ECn  -> g_AcAdapterConnected
	 *   (PDO data)          -> g_PdAdapterConnected
	 *   PD_SOURCE_ON#       -> in Cypress case, PD_SOURCE_ON# can be asserted only after EC turns on one of PD port.
	 *                          in TI case, this pin can reflact the status of PD power sink source as PD will turn on PD port by itself
	 *
	 * OUTPUT from EC:
	 *   EC_AC_PD# (POR IN+200K_Pd) -> O_0 to allow the main rail of PD power; O_1 to gate off the main rail
     *
	 * Initial setting of the variables
	 * Theirs value may be updated later by inputBuffer or by USBC proc.
	 * but the intial status should be sync'd up here.
	 */
	// g_batPresentFlag     = !gpio_read_pin(BAT_IN_N);
	g_ChgAcOK            = gpio_read_pin(CHG_ACOK);
	g_AcAdapterConnected = !gpio_read_pin(AC_PWR_PRNST_N);
	g_PdAdapterConnected = false;

	/* 1. EC_AC_PD# = 0 to allow PC power */
	_PdAdapterEnable();

	/** 2. As long as there's none-zero PDO data,
	 *    then there's possiblity the system is powered by PD.
	 *    Although from FW prespective it is unsured of which exactly source is not powering the board.
	 *    For safety, use the PDO as system AC limit.
	 */
	pd_do_t pdo = { .val = app_usbc_getAcLimitOfHighestPdPort() };
	if ((pdo.fixed_snk.voltage > 240) ||               /* source pdo > 12V (240 * 50 mV) */
		  !gpio_read_pin(PD_SOURCE_ON_N)) {            /* powered by AC or PD but depend on the inter-lock */
	                                                   /* double safty by check both PDO and PD_SOURCE_ONn */
	                                                   /* in case PD_SOURCE_ONn is on but PDO is not valid */
	                                                   /* it will load the default PDO data 2250mA/20000mV */
		_s_u32SysAcLimit = pdo.fixed_snk.op_current * 10;
		_s_u32SysVadpVoltage = pdo.fixed_snk.voltage * 50;

		if (!_s_u32SysAcLimit || !_s_u32SysVadpVoltage) {
			LOG_DBG("[ERROR] Original PDO Cur %d, Vol %d, loading default.", _s_u32SysAcLimit, _s_u32SysVadpVoltage);

			/* Copy the default value */
			_s_u32SysAcLimit = BOARD_PWRSRC_PD_DEFAULT_CURRENT;
			_s_u32SysVadpVoltage = BOARD_PWRSRC_PD_DEFAULT_VOLTAGE;
		}

		_s_u32SysAcLimit = _s_u32SysAcLimit * 95 / 100;

		board_smtbty_setAcLimit( _s_u32SysAcLimit,  _s_u32SysAcLimit * 13 / 10);
		dev_isl9241_ACOKReference(CHGID, 8064);
		LOG_DBG("   >>> Update ACOK_Ref: 8064 mV");

		/* Update PD flags */
		g_PdAdapterConnected = true;
		g_pd_bootup_flag = true;     /* Set to true so USBC thread will check PD capability and */
		                             /* lock low-cap if there's only 5V on VBUS */

		/* tentatively set the power source to PD, since there's 500ms delay of AC by hardware */
		_s_emMainPwrSource = BOARD_PWR_PD;

	} else if (! g_AcAdapterConnected ) {              /* Battery */
		/* PD is not connected, AC is not connected, battery must be connected and powering */
		board_smtbty_setAcLimit(0, 0);
		dev_isl9241_ACOKReference(CHGID, ISL9241_VAL_ACOKRef_MAX);
		LOG_DBG("   >>> Update ACOK_Ref: MAX mV");

		_s_u32SysAcLimit = APP_BATTERY_MAX_DISCHARGE_CURRENT;
		_s_u32SysVadpVoltage = 0;

		/* set power source to BTY */
		_s_emMainPwrSource = BOARD_PWR_BTY;
	} else {                                           /* AC */
		/* PD is not connected and battery is not connected, AC must be connected */
		_PdAdapterDisable();
		board_smtbty_setAcLimit( g_sysAcLimit1, g_sysAcLimit1 * 13 / 10 );
		dev_isl9241_ACOKReference(CHGID, 8064);
		LOG_DBG("   >>> Update ACOK_Ref: 8064 mV");

		_s_u32SysAcLimit = g_sysAcLimit1;
		_s_u32SysVadpVoltage = F_AC_ADAPTER_VIN_VOLTAGE;

		/* set power source to AC */
		_s_emMainPwrSource = BOARD_PWR_AC;
	}

	_s_u32SysPowerMax = _s_u32SysAcLimit * _s_u32SysVadpVoltage;

	LOG_DBG("Initial status,");
	if (_s_emMainPwrSource == BOARD_PWR_PD) {
		pd_do_t rdo = { .val = app_usbc_getAcLimitOfHighestPdPort() };
		LOG_WRN("       PD Voltage: %d", rdo.fixed_snk.voltage * 50);
		LOG_WRN("       PD Current: %d", rdo.fixed_snk.op_current * 10);
	}
	LOG_DBG("    Main Source: %s", (_s_emMainPwrSource == BOARD_PWR_AC) ? "AC Brick" : ((_s_emMainPwrSource == BOARD_PWR_PD) ? "PD Adapter" : ((_s_emMainPwrSource == BOARD_PWR_BTY) ? "Battery" : "AC or PD")) );
	LOG_DBG("    Sys AC limit: %d", _s_u32SysAcLimit);
	LOG_DBG("    Sys Vadapter: %d", _s_u32SysVadpVoltage);
	LOG_DBG("    Sys Power Max: %d", _s_u32SysPowerMax);
}

BOARD_PWR_SRC_TYPE board_pwrSrc_getCurrentPowerSource (void)
{
	return _s_emMainPwrSource;
}

/**
 * @brief board power source status monitor
 */
static void board_pwrSrc_stateMonitor (void)
{
	/* *** GPIOs to variables mapping ***
	 * INPUT to EC:
	 *   BAT_IN#             -> g_batPresentFlag
	 *   CHG_ACOK            -> g_ChgAcOK
	 *   AC_POWER_PRSNT_ECn  -> g_AcAdapterConnected
	 *   (PDO data)          -> g_PdAdapterConnected
	 *   PD_SOURCE_ON#       -> in Cypress case, PD_SOURCE_ON# can be asserted only after EC turns on one of PD port.
	 *                          in TI case, this pin can reflact the status of PD power sink source as PD will turn on PD port by itself
	 *
	 * OUTPUT from EC:
	 *   EC_AC_PD# (POR IN+200K_Pd) -> O_0 to allow the main rail of PD power; O_1 to gate off the main rail
	 */
	LOG_DBG("  ++++ app_pwrSrc_stateMonitor loop start");
	LOG_DBG("       AC_PWR = %d; PD_PWR = %d; BATY = %d; ACOK = %d", g_AcAdapterConnected, g_PdAdapterConnected, g_batPresentFlag, g_ChgAcOK);
#if (PD_TRIPPORT_ENABLE)
	if ((BRDID_isLilac || BRDID_isLilac_KD) && (!BRDID_isRE)) {
		/* Select the higher cap type-c port */
		if ((g_PdAdapterConnected && g_batPresentFlag) ||
			(g_AcAdapterConnected && g_PdAdapterConnected && (_s_emMainPwrSource == BOARD_PWR_AC))) {
			/* battery plugin and switch to highest cap */
			/* ac plugin and switch to highest cap. Because HW will auto switch to ac power source*/
			if (app_usbc_getAcLimitOfHighestPdPort()) {
					/* Cannot access PD I2C in this task. It may cause I2C conflict */
					g_ccgxUpdateSinkPath = 1;
					/* Signal USBC task */
					app_usbc_giveSem();
			}
		}
	}
#endif
	/* Endy's formula */
	if (g_AcAdapterConnected) {
		if (g_batPresentFlag) {
			_PdAdapterDisable();
			board_smtbty_setAcLimit( g_sysAcLimit1, g_sysAcLimit1 * 13 / 10 );
			_s_u32SysAcLimit = g_sysAcLimit1;
			_s_u32SysVadpVoltage = F_AC_ADAPTER_VIN_VOLTAGE;
			LOG_DBG("   >>> Update AcLimit1: %d mA", g_sysAcLimit1);
		}
	} else {
		pd_do_t pdo = { .val = app_usbc_getAcLimitOfHighestPdPort() };

		/* Set system AC limit to 95% of Type-C PDO */
		_s_u32SysAcLimit = (pdo.fixed_snk.op_current * 10) * 95 / 100;
		_s_u32SysVadpVoltage = pdo.fixed_snk.voltage * 50;
		/* pdo read here might be 0 due to battery power on, update AcLimit anyway.*/

		board_smtbty_setAcLimit( _s_u32SysAcLimit, _s_u32SysAcLimit * 13 / 10 );
		_PdAdapterEnable();
	}

	/* Identify the power source - start */
	if (g_ChgAcOK) {
		if (_isPdAdapterGateOff()) {
			_s_u32SysAcLimit = g_sysAcLimit1;
			_s_u32SysVadpVoltage = F_AC_ADAPTER_VIN_VOLTAGE;

			_s_emMainPwrSource = BOARD_PWR_AC;
		} else {
			pd_do_t pdo = { .val = app_usbc_getAcLimitOfHighestPdPort() };

			/* Set system AC limit to 95% of Type-C PDO */
			_s_u32SysAcLimit = (pdo.fixed_snk.op_current * 10) * 95 / 100;
			_s_u32SysVadpVoltage = pdo.fixed_snk.voltage * 50;

			if (g_AcAdapterConnected) {
				_s_emMainPwrSource = BOARD_PWR_AC_OR_PD;
			} else {
				_s_emMainPwrSource = BOARD_PWR_PD;
			}
		}

		/* Update charger AC prochot limit */
		dev_isl9241_AdapterACProchotL(CHGID, _s_u32SysAcLimit * 95 / 100);   /* Update charger ACProchotL threshold */
	} else {
		_s_u32SysAcLimit = APP_BATTERY_MAX_DISCHARGE_CURRENT;
		_s_u32SysVadpVoltage = 0;

		_s_emMainPwrSource = BOARD_PWR_BTY;

		/* Update charger DC prochot limit */
		dev_isl9241_AdapterDCProchotL(CHGID, _s_u32SysAcLimit * 95 / 100);   /* Update charger DCProchotL threshold */
		if (g_isThrottleApuInDcOnly) {
			dev_isl9241_regRMW(CHGID, DEV_ISL9241_REG_Control1, cbit(3), cbit(3)); /* set PSYS = enabled so DEV_ISL9241_REG_DCProchotL taking effect */
		}
	}
	/* Identify the power source - end */

	if (g_AcAdapterConnected) {
		_s_updateAcRefFlag = true;
		k_timer_start(&g_pwrSrcDelay, K_MSEC(2000), K_NO_WAIT);  /* 2000ms */
	} else if (g_PdAdapterConnected) {
		_s_updateAcRefFlag = true;
		k_timer_start(&g_pwrSrcDelay, K_MSEC(10), K_NO_WAIT);    /* 10ms */
	} else {
		_s_updateAcRefFlag = false;
		k_timer_start(&g_pwrSrcDelay, K_MSEC(1), K_NO_WAIT);     /* 10ms */
		dev_isl9241_ACOKReference(CHGID, ISL9241_VAL_ACOKRef_MAX);
		LOG_DBG("   >>> Update ACOK_Ref: MAX mV");
	}

	_s_u32SysPowerMax = _s_u32SysAcLimit * _s_u32SysVadpVoltage;
}

/**
 * board_pwrSrc_delayHandler
 *
 * @param void
 * @return void
 *
 * @note
 *  timer callback to delay handle the power source event
 */
static void board_pwrSrc_delayHandler(struct k_timer *timer)
{
	if (_s_updateAcRefFlag) {
		dev_isl9241_ACOKReference(CHGID, 8064);
		LOG_DBG("   >>> Update ACOK_Ref: 8064 mV");
		_s_updateAcRefFlag = false;
	}

	LOG_DBG("      Main Source: %s", (_s_emMainPwrSource == BOARD_PWR_AC) ? "AC Brick" : ((_s_emMainPwrSource == BOARD_PWR_PD) ? "PD Adapter" : ((_s_emMainPwrSource == BOARD_PWR_BTY) ? "Battery" : "AC or PD")) );
	LOG_DBG("     Sys AC limit: %d", _s_u32SysAcLimit);
	LOG_DBG("     Sys Vadapter: %d", _s_u32SysVadpVoltage);
	LOG_DBG("    Sys Power Max: %d", _s_u32SysPowerMax);
	LOG_DBG("  ---- app_pwrSrc_stateMonitor loop end");

	if (BOARD_PWR_BTY == _s_emMainPwrSource) {
		if (g_isThrottleApuInDcOnly) {
			/* do nothing */
		} else {  /* Charger power saving */
			dev_isl9241_battery_only(CHGID, true);
		}
	} else {
		dev_isl9241_battery_only(CHGID, false);
	}

	/**
	 * Hook of the app_manOs trigger for power source changing.
	 */
	app_manOs_PwrSourceChange();

	/**
	 * Setup PROCHOT# gate on power source changing
	 * The IOEXP only works in S5/S3/S0
	 */
	if (app_pseq_systemState() >= SYSTEM_S0_STATE) {
		dev_isl9241_setProchot();
	}
}

/**
 * board_pwrSrcThread
 *
 * @param [in]                P1;     thread input 1
 * @param [in]                P2;     thread input 2
 * @param [in]                P3;     thread input 3
 *
 * @note
 *  board power source handler main thread
 */
void board_pwrSrc_thread(void *p1, void *p2, void *p3)
{
	static bool _s_hasBty = false;

	k_timer_init(&g_pwrSrcDelay, board_pwrSrc_delayHandler, NULL);

	task_pwrsrcSlpReady = (uint8_t*) p2;
	
	if (task_pwrsrcSlpReady != NULL)
		*task_pwrsrcSlpReady |= BIT(0);

	while(1) {
		/**
		* wait sem for available jobs
		*/
		k_sem_take(&_s_statusChangeSem, K_FOREVER);

		if (task_pwrsrcSlpReady != NULL)
			*task_pwrsrcSlpReady &= ~BIT(0);

		/* Power source state machine and monitor */
		board_pwrSrc_stateMonitor();

		/* don't sleep if AC and DC present */
		if (board_pwrSrc_hasAcPowerSource() && board_battery_isPresent(0)) {
			/* do nothing */
		} else {
			/* if bty status changed, not sleep */
			if (_s_hasBty != board_battery_isPresent(0)) {
				_s_hasBty = board_battery_isPresent(0);
			} else {
				if (task_pwrsrcSlpReady != NULL)
					*task_pwrsrcSlpReady |= BIT(0);
			}
		}
	}
}

/**
 * 0/1 : PwrSrc: AC/PD/BY
 *
 * 4:    g_AcAdapterConnected
 * 5:    g_PdAdapterConnected
 * 6:    g_ChgAcOK
 *
 * 10/11/12/13: _s_u32SysAcLimit     (little-endian)
 * 14/15/16/17: _s_u32SysVadpVoltage (little-endian)
 * 18/19/1A/1B: _s_u32SysVadpVoltage (little-endian)
 */
 uint8_t board_pwrSrc_fwStHandler (uint8_t isRead, uint8_t ui8Idx, uint8_t * pui8Data)
 {
	 if (ui8Idx >= MD_ACPI_HYPERPLANE_SELECTOR_OFFSET)
	 	return 0;

 	static uint8_t * _s_pStr[] = {
 			"AC",
 			"PD",
 			"BY"
 		};

 	if (isRead) {
 		switch (ui8Idx) {
 			case 0x00: case 0x01:
 				*pui8Data = _s_pStr[(uint32_t)_s_emMainPwrSource][ui8Idx];
 				break;
 			case 0x04:
 				*pui8Data = g_AcAdapterConnected;
 				break;
 			case 0x05:
 				*pui8Data = g_PdAdapterConnected;
 				break;
 			case 0x06:
 				*pui8Data = g_ChgAcOK;
 				break;
 			case 0x10: case 0x11: case 0x12: case 0x13:
 				*pui8Data = *(((uint8_t *)&_s_u32SysAcLimit) + (ui8Idx - 0x10));
 				break;
 			case 0x14: case 0x15: case 0x16: case 0x17:
 				*pui8Data = *(((uint8_t *)&_s_u32SysVadpVoltage) + (ui8Idx - 0x14));
 				break;
 			case 0x18: case 0x19: case 0x1A: case 0x1B:
 				*pui8Data = *(((uint8_t *)&_s_u32SysPowerMax) + (ui8Idx - 0x18));
 				break;
 			default:
 				break;
 		}

 		return 1;
 	}

 	return 0;
 }

 /**
  * @brief set ACOK reference before entering vci
  */
 void board_pwrSrc_setACOKReference_vci(void)
 {
 	/* if ACOK_Ref is MAX, CHG_ACOK can never assert after it enters VCI mode. */
 	dev_isl9241_ACOKReference(0, 17568);
 }

