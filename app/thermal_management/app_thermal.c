/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <zephyr.h>
#include <errno.h>
#include <assert.h>
#include <logging/log.h>
#include "app_thermal.h"
#include "app_pseq.h"
#include "f_nv_options.h"
#include "fan.h"
#include "task_handler.h"
#include "board_config.h"
#include "board_pwrSrc.h"
#include "dev_sbtsi.h"
#include "app_acpi.h"
#include "i2c_hub.h"
#include "dev_tmp432.h"
#include "board_thermal.h"
#include "espi_hub.h"
LOG_MODULE_REGISTER(thermal, CONFIG_THERMAL_MGMT_LOG_LEVEL);


static uint32_t _u32AppliedP3tLimit = 0;
static uint32_t _u32RequiredP3tLimit = 0;

static struct k_work_poll thermal_work;
static struct k_poll_event thermal_work_event;
static struct k_poll_signal thermal_work_signal;

/* ************************** *
 *     global valuable        *
 * ************************** */
uint8_t g_p3tConfigLimit = 0xFF;

uint8_t g_u8apmlDelayCnt = 0;


/**
 * @brief apply the P3T budget based on current status
 */
static void _applyP3tSetting (void)
{
	/*
	 * do nothing in pre-boot phase
	 */
	if (ACPI_isHostNotifyDisable())
		return;

	uint8_t p3tLimitEn_DC, p3tLimitEn_AC;
	GET_NV_OPTIONS(thm_p3tLimitEn_DC, p3tLimitEn_DC);
	GET_NV_OPTIONS(thm_p3tLimitEn_AC, p3tLimitEn_AC);

	/*
	 * never use P3T command if options is off
	 */
	if (!p3tLimitEn_DC && !p3tLimitEn_AC) {
		return;
	}

	/*
	 * Apply P3T limit in S0 after PMFW ready
	 */
	if (_u32RequiredP3tLimit > SYS_CONFIG_MAX_P3T_LIMIT) {
		LOG_DBG("[WARNING] Required P3T Limit %d > Max. %d, fix it at MAX.", _u32RequiredP3tLimit, SYS_CONFIG_MAX_P3T_LIMIT);
		_u32RequiredP3tLimit = SYS_CONFIG_MAX_P3T_LIMIT;
	}
	if (_u32AppliedP3tLimit != _u32RequiredP3tLimit) {
		uint8_t retry = 2;
		uint32_t retVal;

		while (retry) {
					/* Skip SB-TSI in Zx */
		if (!espihub_socInZx()) {
			retVal = dev_sbi_writeP3tLimit(SBRMI_SLV_ADDRESS_PKG0, _u32RequiredP3tLimit);
			if (retVal == _u32RequiredP3tLimit) {
				LOG_DBG("Set P3T limit to %d (%08X) success.", retVal, retVal);
				_u32AppliedP3tLimit = retVal;
				break;
			}
		}
			retry --;
		}
	}
}

/**
 * @brief update the P3T budget based on current status
 */
void app_thermal_updateP3tSetting(uint32_t p3tLimit)
{
	if (0xFFFFFFFF != p3tLimit) {
		_u32RequiredP3tLimit = p3tLimit;
		k_poll_signal_raise(&thermal_work_signal, 1);
	} else if (0xFF != g_p3tConfigLimit) {
		_u32RequiredP3tLimit = 1000ul * g_p3tConfigLimit;
		k_poll_signal_raise(&thermal_work_signal, 1);
	}
}

/**
 * @brief refresh the P3T budget based on current status
 */
void app_thermal_refreshP3tSetting(void)
{
	k_poll_signal_raise(&thermal_work_signal, 1);
}

/**
 * @brief reset the P3T to default value
 */
void app_thermal_resetP3tSetting (void)
{
	_u32AppliedP3tLimit = 0;
	_u32RequiredP3tLimit = 0;
}

/************************************
 *      Thermal main task           *
 ************************************/
/**
 * @brief thermal tick to resume thread after system enter S0 after delay
 */
static void _app_thermal_tick(struct k_timer *timer)
{

	if (app_pseq_systemState() == SYSTEM_S0_STATE) {
		if (g_u8apmlDelayCnt < APML_MB_DELAY_SECOND) {
			g_u8apmlDelayCnt ++;
		} else {
			resume_tasks(THRML_MGMT_TASK_NAME);
		}
	} else {
		g_u8apmlDelayCnt = 0;
	}
}

K_TIMER_DEFINE(thermal_timer,_app_thermal_tick,NULL);

/**
 * @brief event callback for the P3T events
 */
static void _THL_eventCallback (struct k_work *w)
{
	if (thermal_work_signal.result) {
		_applyP3tSetting();
	}
	thermal_work_event.state = K_POLL_STATE_NOT_READY;
	thermal_work_signal.signaled = 0;
	k_work_poll_submit(
		&thermal_work,
		&thermal_work_event, 1,
		K_FOREVER);
}

/**
 * @brief thermal init
 *
 * @retval True if successful.
 */
bool app_thermal_init( void )
{
	k_poll_signal_init(&thermal_work_signal);
	k_poll_event_init(&thermal_work_event,
					  K_POLL_TYPE_SIGNAL,
					  K_POLL_MODE_NOTIFY_ONLY,
					  &thermal_work_signal);
	k_work_poll_init(&thermal_work, _THL_eventCallback);
	k_work_poll_submit(
		&thermal_work,
		&thermal_work_event, 1,
		K_FOREVER);
	k_timer_start(&thermal_timer,K_MSEC(300),K_MSEC(300));

	md_acpiplanes_register_fun(board_thermal_AcpiHandler, 0xB1);

	return true;
}

/**
 * @brief Routine that handles thermal application.
 *
 * thermalmgmt_thread must run after system enter S0 and APU boot up SMU ready
 * happen.
 *
 * @param p1 thread run period.
 * @param p2 thread sleep ready.
 * @param p3 reserved.
 */
void thermalmgmt_thread(void *p1, void *p2, void *p3)
{
	uint32_t period = *(uint32_t *)p1;
	uint8_t *task_tmlSlpReady = (uint8_t *)p2;
	static enum system_power_state lastPwrSt = SYSTEM_INIT_STATE;
	enum system_power_state pwrSt;
	board_thermal_info Borad_Thermal_Info;
	app_thermal_init();
	while (1) {
		k_msleep(period);
		if (task_tmlSlpReady != NULL)
			*task_tmlSlpReady &= ~BIT(0);
		pwrSt = app_pseq_systemState();

		if (lastPwrSt != pwrSt) {
			if (SYSTEM_S0_STATE == pwrSt) {
				/* Set every time back to S0  */
				board_thermal_setResistanceCorrection(false);
			}

			lastPwrSt = pwrSt;
		}
		/*
		 * FIXME/TODO: EC should stop sensor polling while SoC in Z-Status.
		 * EC should resume the polling no sooner than 5ms after exit from low power state.
		 */
		if (SYSTEM_S0_STATE == pwrSt) {
			k_poll_signal_raise(&thermal_work_signal, 1);
			board_thermal_getinfo(&Borad_Thermal_Info);
			board_thermal_reporter(Borad_Thermal_Info);
		}
		if (task_tmlSlpReady != NULL)
		  *task_tmlSlpReady |= BIT(0);
	}
}

