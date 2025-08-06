/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include "app_sleep.h"
#include "mchp_rtc.h"
#include "app_pseq.h"
#include "board_smtbty.h"
#include "board_pwrSrc.h"
#include "f_nv_options.h"
#include "board_sleep.h"
#include "board_config.h"
#include "task_handler.h"
#include "app_vci.h"
#include <arch/arm/aarch32/cortex_m/cmsis.h>
#include <drivers/interrupt_controller/intc_mchp_xec_ecia.h>
#include <logging/log.h>

LOG_MODULE_REGISTER(sleep, CONFIG_SLEEP_LOG_LEVEL);

/* ************************** *
 *          Macro             *
 * ************************** */
#define PWRSAVER_WAIT_CYCLE               (1200)
#define VCI_WAIT_CYCLE               	  (600)
/* ************************** *
 *     static valuable        *
 * ************************** */
static unsigned int _s_sleep_wait_count = 0;
static unsigned int _s_vci_wait_count = 0;
/* ************************** *
 *     global valuable        *
 * ************************** */
extern int OSIdleCtr;
bool _s_rtcWake = false;
uint8_t _s_rtcCycle = 0;

/**
 * @brief sleep rtc interrupt handler.
 */
static void app_sleep_rtc_isr(void)
{
	_s_rtcWake = true;
	_s_rtcCycle ++;
	if(_s_rtcCycle == 300) {
	_s_rtcWake = false;
	_s_rtcCycle = 0;
	}
	LOG_DBG("Wakeup by RTC timer");
}

/**
 * @brief sleep power saving mode
 */
void app_sleep_PwrSaver(void)
{
	uint16_t slpDurtion_x1s = 61;

#ifdef CONFIG_POWER_SOURCE_MANAGEMENT
		/* Sleep 3s if has AC but DC */
		if (board_pwrSrc_hasAcPowerSource()) {
			slpDurtion_x1s = 3;
		}
#endif /* CONFIG_POWER_SOURCE_MANAGEMENT */
		__disable_irq();
		board_slp_Sleep(SLP_SYSTEM_HEAVY_SLEEP, slpDurtion_x1s);
		__NOP(); __NOP();
		__DSB();    /* Data Synchronization Barrier */
		__WFI();
		__ISB();    /* Instruction Synchronization Barrier */
		board_slp_Wakeup();
		__NOP(); __NOP();
		__enable_irq();
}

/**
 * @brief task wait for interrupt
 */
void task_wfi(void)
{
		if (all_tasks_sleep_ready()) {
			_s_sleep_wait_count++;  /* check again to ignore ready to false in 6s */
			if (_s_sleep_wait_count>600) {
				__WFI();
				_s_sleep_wait_count = 0;
			} 
		} else {
			LOG_DBG("NOT READY");
			_s_sleep_wait_count = 0;
		}
}

/**
 * @brief task wait for sleep
 */
void task_wait_for_sleep(void)
{
		if((_s_rtcWake == true) && all_tasks_sleep_ready()) {
			_s_rtcWake = false;
			app_sleep_PwrSaver();
		} else if (all_tasks_sleep_ready()) {
			k_msleep(10);
			_s_sleep_wait_count ++;  /* check again to ignore ready to false in 6s */

			if (_s_sleep_wait_count > PWRSAVER_WAIT_CYCLE) {
				app_sleep_PwrSaver();
				_s_sleep_wait_count = 0;
			} 
		} else {
			LOG_DBG("NOT READY");
			_s_sleep_wait_count = 0;
		}
}

/**
 * @brief idle thread with lowest priority and can enter only when high priority tasks are all idle
 */
void idle_thread(void *p1, void *p2, void *p3)
{
	k_msleep(2000); //wait for sys init ready
	md_rtc_init(app_sleep_rtc_isr);
	while(1) {
		enum system_power_state st = app_pseq_getPwrStatus();
		if (SYSTEM_S3_STATE != st && SYSTEM_S5_STATE != st && SYSTEM_G3_STATE != st) {
			__disable_irq();                      /* disable global interrupt */
			EC_DEBUG_LED(0);                      /* turn off DBG_LED */

			/* ESPI_WAKE_ONLY can be enabled while global interrupt is disabled */
			/* so as to avoid interrupt storm */
			mchp_xec_ecia_girq_src_en(MCHP_GIRQ22_ID, 9);

			OSIdleCtr++;
			SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;    /* Set SLEEPDEEP bit so it can go to sleep */
			__NOP();
			__DSB();    						  /* Data Synchronization Barrier */
			task_wfi();    						  /* Wait for interrupt */
			__ISB();    						  /* Instruction Synchronization Barrier */
			__NOP();
			SCB->SCR &= ~(SCB_SCR_SLEEPDEEP_Msk); /* Clear SLEEPDEEP bit so __wfi will result in only WAIT mode */
			EC_DEBUG_LED(1);                      /* turn on DBG_LED */

			mchp_xec_ecia_girq_src_dis(MCHP_GIRQ22_ID, 9);

			__NOP();
			__NOP();
			__NOP();
			__NOP();
			__NOP();
			__NOP();
			__enable_irq();
		} else if (SYSTEM_G3_STATE == app_pseq_systemState()){ 
#ifdef CONFIG_VCI
#if (!STANDBY_WITH_G3_POWER)  // VCI_OUT low may not power off EC_ALW power rail in S5 case.
			/* VCI_OUT low, so turn off EC VTR power rail */
			if (all_tasks_sleep_ready()) {	
				k_msleep(10);		
				_s_vci_wait_count++;
			if (_s_vci_wait_count > VCI_WAIT_CYCLE) {
				app_vci_vtroff();
				_s_vci_wait_count = 0;
				}
			}
#endif
#endif
		} else { /*  Sleep only enabeld for S3/S5/G3 */
			#ifndef CONFIG_SHELL
			task_wait_for_sleep();
			#endif
		}
	}
}

