/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include <soc.h>
#include <zephyr.h>
#include <logging/log.h>
#include <drivers/interrupt_controller/intc_mchp_xec_ecia.h>
#include "u_misc.h"
#include "scicodes.h"
#include "board_id.h"
#include "board_sleep.h"
#include "mchp_rtc.h"
#include "app_acpi.h"
#include "f_nv_options.h"
#include "board_config.h"
#include <arch/arm/aarch32/cortex_m/cmsis.h>

LOG_MODULE_DECLARE(sleep, CONFIG_SLEEP_LOG_LEVEL);

/* ************************** *
 *          Macro             *
 * ************************** */
#define __KSI_NUM__       8
#define __KSI_DEBOUNCE__  10        /* 10ms */

/*
 * Bit0 - UART0
 * Bit1 - UART1
 */
#define _BLK_ACT_FLAG_UART0        0x000000001
#define _BLK_ACT_FLAG_UART1        0x000000002
#define _BLK_ACT_FLAG_TIMER16_0    0x000000004
#define _BLK_ACT_FLAG_TIMER16_1    0x000000008
#define _BLK_ACT_FLAG_TIMER16_2    0x000000010
#define _BLK_ACT_FLAG_TIMER16_3    0x000000020
#define _BLK_ACT_FLAG_TIMER32_0    0x000000040
#define _BLK_ACT_FLAG_TIMER32_1    0x000000080
#define _BLK_ACT_GIRQ23_TIMER16_0  0x000000100
#define _BLK_ACT_GIRQ23_TIMER16_1  0x000000200
#define _BLK_ACT_GIRQ23_TIMER16_2  0x000000400
#define _BLK_ACT_GIRQ23_TIMER16_3  0x000000800
#define _BLK_ACT_GIRQ23_TIMER32_0  0x000001000
#define _BLK_ACT_GIRQ23_TIMER32_1  0x000002000
#define _BLK_ACT_SYSTICK           0x000004000
#define _BLK_ACT_GIRQ15_UART0      0x000008000
#define _BLK_ACT_GIRQ15_UART1      0x000010000
#define _BLK_ACT_KSCAN             0x000020000

/* ************************** *
 *     static valuable        *
 * ************************** */
static uintptr_t uart0_regbase = DT_REG_ADDR(DT_NODELABEL(uart0));
static uintptr_t espi_iom_regsbase = DT_REG_ADDR(DT_NODELABEL(espi0));
static bool _s_sleepFlag = false; 
static uint64_t _s_gpioOffFlags[4] = {0ull, 0ull, 0ull, 0ull};
static uint8_t _s_rtosTimer_prld;
/* KBC GPIO for KSI and KSO */
static uint32_t KSI_list[] = {
	KEYBOARD_KSI_LIST
};
static uint32_t KSO_list[] = {
	KEYBOARD_KSO_LIST
};
static uint8_t _s_ksiMonitor = 0;
static uint32_t _s_blkActFlag = 0;

/** ************************* *
 *     global valuable        *
 * ************************** */
uint8_t g_ui8isKbcWakeEvent = 0;

/**
 * @brief power off GPIO when enter sleep mode. Except GPIO in pinsActiveInSleepMode table
 */
void slp_gpioPwrGate(void)
{
	uint32_t pinsActiveInSleepMode[] = {
		APU_RST_N,
		PM_PWRBTN,
		PWRBTN_EC_IN_N,
		USBC1_I2C_INT_N,
		USBC2_I2C_INT_N,

		SLP_S5,
		SLP_S3,
		EC_SLP_S5_N,
		EC_SLP_S3_S0A3_N,

		EC_SCI_N,
		PM_RSMRST,

		EC_18ALW_EN,
		EC_ALW_EN,

		DDR5_SODIMM_PWR_EN,
		DDR5_PWR_EN,

		CHG_ACOK,

		CAP_LED_N,
		NUM_LED_N,
		SCROLL_LED_N,

		/* POR_INIT_GPIO */
		EC_AC_PD_N,
		BAT_IN_N /*Need for BAT detect*/,
		MPM_EVENT_N,
		EC_PWRBRK_N,
		EVAL_19V_EN,
		EVAL_SLOT_PWR,
		EVAL_PWREN,
		EVAL_PWRGD,
		EC_BOMAKO_EN,
		I2C_EXP_INT0_N,

		POR_INIT_PWRSEQ,

		AC_PWR_PRNST_N,

		KEYBOARD_KSI_LIST,
		KEYBOARD_KSO_LIST,
#ifdef EC_DEBUG_LED
		EC_LED_N,
#endif
	};
  _s_gpioOffFlags[0] = 0ull;
  _s_gpioOffFlags[1] = 0ull;
  _s_gpioOffFlags[2] = 0ull;
  _s_gpioOffFlags[3] = 0ull;

  for (uint8_t i = 0; !GPIO_isNullPin( _s_autogen_PorInitTable[i] ); i++) {
    uint32_t pin = _s_autogen_PorInitTable[i];
      if (MCHP_GPIO_CTRL_PWRG_VTR_IO != gpio_get_power(pin))
        continue;

      bool skip = false;
      for(uint8_t j = 0; j < sizeof(pinsActiveInSleepMode) / sizeof(uint32_t); j++) {
        if (pin == pinsActiveInSleepMode[j] ) {
          skip = true;
          break;
        }
      }

      if (!skip) {
        _s_gpioOffFlags[i / 64] |= (1ull << (i % 64));
        gpio_set_power(pin, MCHP_GPIO_CTRL_PWRG_OFF);
      }
  }
}

/**
 * @brief restore the GPIO from power off to on when system resume
 */
void slp_gpioPwrRestore(void)
{
  uint32_t ops;
  for (uint8_t i = 0; i < 4; i++) {
    ops = 0;
    while (ops < 64) {
      ops = u_misc_u64lowestOneBit(_s_gpioOffFlags[i], ops);
      if (ops >= 64)
        break;

      gpio_set_power(_s_autogen_PorInitTable[i * 64 + ops], MCHP_GPIO_CTRL_PWRG_VTR_IO);
      ops += 1;
    }
  }
}

/**
 * @brief Wake up from keyboard from S0i3
 */
void board_slp_wake_up_from_kb(void)
{
  uint8_t m_espi_ResetInS0i3;
  GET_NV_OPTIONS(espi_ResetInS0i3 , m_espi_ResetInS0i3);

  if (_s_ksiMonitor) {
	_s_ksiMonitor = 0;
	/**
	 * set g_ui8isKbcWakeEvent so KBC will be re-init as long as VW is re-enabled.
	 * there will be IRQ1 sync up hence SO will treat the wake source as KBC.
	 */
	 if (m_espi_ResetInS0i3) {
		g_ui8isKbcWakeEvent = 1;
		LOG_DBG("set KbcWakeEvt = %d", g_ui8isKbcWakeEvent);
	 }

	/**
	 * Issue QEvt 0 is just trigger the system up
	 */
	LOG_DBG("Wake up from keyboard!");
	ACPI_NotifyHost(ACPI_SCI_KB_WAKEUP);
  }
}

/**
 * @brief enable the KSI and KSO wakeup
 */
void board_slp_enableKSxWakeup(void)
{
	_s_ksiMonitor = 1;
}

/**
 * @brief disable the KSI and KSO wakeup
 */
void board_slp_disableKSxWakeup(void)
{
	_s_ksiMonitor = 0;
}

/**
 * @brief enable the KSI and KSO power
 */
void board_slp_enableKSxPwr(void)
{
	/* 01. KSO PWR_ON+O1 */
	for (uint8_t i = 0; i < sizeof(KSO_list) / sizeof(uint32_t); i++) {
		uint32_t pin = KSO_list[i];
		gpio_set_power(pin, MCHP_GPIO_CTRL_PWRG_VTR_IO);
		gpio_write_pin(pin, 0);
	}

	/* 02. KSI PWR_ON+LEVEL */
	for (uint8_t i = 0; i < sizeof(KSI_list) / sizeof(uint32_t); i++) {
		uint32_t pin = KSI_list[i];
		gpio_set_power(pin, MCHP_GPIO_CTRL_PWRG_VTR_IO);
		/* INT_FALLING */
	}
}

/**
 * @brief disable the KSI and KSO power
 */
void board_slp_disableKSxPwr(void)
{
	/* 01. KSO PWR_OFF */
	for (uint8_t i = 0; i < sizeof(KSO_list) / sizeof(uint32_t); i++) {
		uint32_t pin = KSO_list[i];
		gpio_set_power(pin, MCHP_GPIO_CTRL_PWRG_OFF);
	}

	/* 02. KSI PWR_OFF */
	for (uint8_t i = 0; i < sizeof(KSI_list) / sizeof(uint32_t); i++) {
		uint32_t pin = KSI_list[i];
		gpio_set_power(pin, MCHP_GPIO_CTRL_PWRG_OFF);
	}
}

/**
 * @brief disable the KSI and KSO power
 *
 * @param         mode:     sleep mode SLP_SYSTEM_LIGHT_SLEEP or SLP_SYSTEM_HEAVY_SLEEP
 * @param     duration:     auto wake up duration when enter sleep mode
 */
void board_slp_Sleep(SLP_PCR_EM_SLEEP_MODE mode, uint16_t duration)
{
	struct uart_regs *UART0 = (struct uart_regs *)uart0_regbase;
	struct espi_iom_regs *ESPI_IOM_REGS = (struct espi_iom_regs *)espi_iom_regsbase;

	/* start from 0. this routine should check each status every time.*/
	_s_blkActFlag = 0;

	if (SLP_PCR_CPU_CLK_DIVIDE_48 != slp_pcr_getProcessorClkDid()) {
		slp_dis_all_gpio_girq();
		int key = irq_lock();
		_s_sleepFlag = true;
#ifdef EC_DEBUG_LED
		EC_DEBUG_LED(0);       /* Make sure DBG LED is turned off */
#endif
		LOG_DBG("System goes to sleep => %d!!!", mode);
		_s_rtosTimer_prld = slp_rtosTimer_read_prld();

		/* don't use halt as it can casue unexpected interrupt */
		slp_rtosTimer_disable();
		/* <<== power dissipation sensitive. (10mA) */
		slp_gpioPwrGate();

		/** !!NOT!! sensitive. (0.3mA)
		 * disable devices (SysTick, ADC, LPC/eSPI, DbgCtrl, ARM TRACE, PECI, VREF_VTT etc.)
		 */

		/**
		 * Turn ESPI_ACTIVATE on so can setup the block into idle status. otherwise, 
		 * the block cannot repsond on settings.
		 *
		 * According to datasheet,
		 * When this bit is 0, the logical device is powered down and inactive.  
		 * Except for the eSPI Activate Register itself, clocks to the block are
		 * gated and the eSPI Logical Device will permit the main oscillator to
		 * be shut down.
		 */
		ESPI_IOM_REGS->ACTV = 1;
		/* disable ESPI_RST interrupt, otherwise the system will be waken up timely */
		ESPI_IOM_REGS->ERIE = 0;// disable ESPI_RST Intr
		mchp_xec_ecia_girq_src_dis(MCHP_GIRQ19_ID, MCHP_ESPI_RESET_GIRQ_POS);// GIRQ19, bit7: eSPI_RESET

		/**
		 * The low power behavior of eSPI is controlled by the BAR Inhibit Register. 
		 * It is not affected by a SLEEP_ENABLE signal from the chip's PCR unit
		 */
		ESPI_IOM_REGS->PCBINH[0] = 0xFFFFFFFF;
		ESPI_IOM_REGS->PCBINH[1] = 0xFFFFFFFF;
		/**
		 * So I2C can enter idle status
		 */
		slp_i2c_block_disable();

		/* Save UART active status */
		_s_blkActFlag |= ((UART0->ACTV) ? _BLK_ACT_FLAG_UART0 : 0x00);

		/* SysTick need to be turned off, otherwise interrupt never stops */
		if (slp_systick_isEnabled()) {
			_s_blkActFlag |= _BLK_ACT_SYSTICK;
			slp_systick_halt();
		}

		if (g_ui8MondernStandbySupport) {
			uint8_t kbcWake;
			GET_NV_OPTIONS(f_s0i3KbcWake, kbcWake);
			if (kbcWake) {
				board_slp_enableKSxWakeup();
			} else {
				mchp_xec_ecia_girq_src_dis(MCHP_GIRQ21_ID, MCHP_KEYSCAN_GIRQ_POS);
				board_slp_disableKSxPwr();
				_s_blkActFlag |= _BLK_ACT_KSCAN;
			}
		} else {
				mchp_xec_ecia_girq_src_dis(MCHP_GIRQ21_ID, MCHP_KEYSCAN_GIRQ_POS);
				board_slp_disableKSxPwr();
				_s_blkActFlag |= _BLK_ACT_KSCAN;
		}

		ESPI_IOM_REGS->ACTV = 0;

		slp_pcr_setTargetSleepMode(mode);
		slp_pcr_blkAllIdle();

    if (_s_blkActFlag & _BLK_ACT_FLAG_UART0) {
        UART0->ACTV = 0;

		if (mchp_xec_ecia_girq_src_enread(MCHP_GIRQ15_ID, MCHP_UART_0_GIRQ_BIT)) {
				_s_blkActFlag |= _BLK_ACT_GIRQ15_UART0;
				mchp_xec_ecia_girq_src_clr(MCHP_GIRQ15_ID, MCHP_UART_0_GIRQ_BIT); // Clear en_bit of UART0
		}
	}

		slp_pcr_wait4AssertedBlkIdle();

		md_rtc_setAlarm(duration);

		slp_pcr_setProcessorClkDid(SLP_PCR_CPU_CLK_DIVIDE_48);

		/**
		 * __wfi() cannot take any effect if IRQ is disabled
		 * Don't do __wfi before exit critical zone.
		 */
		irq_unlock(key);
		slp_en_all_gpio_girq();
	}
}

/**
 * @brief Wake up from sleep mode.
 *
 * @retval True if successful.
 */
bool board_slp_Wakeup()
{
	/**
	 * Don't have to disable/enable irq in this function as it is only invoked in IRQ disabled context
	 * But just in case
	 */
	struct espi_iom_regs *ESPI_IOM_REGS = (struct espi_iom_regs *)espi_iom_regsbase;
	bool ret = false;
	struct uart_regs *UART0 = (struct uart_regs *)uart0_regbase;
	if (SLP_PCR_CPU_CLK_DIVIDE_1 != slp_pcr_getProcessorClkDid() && _s_sleepFlag) {
		int key = irq_lock();
		_s_sleepFlag = false;
		slp_pcr_setProcessorClkDid(SLP_PCR_CPU_CLK_DIVIDE_1);

		md_rtc_clearAlarm();
		slp_gpioPwrRestore();
		if (_s_blkActFlag & _BLK_ACT_KSCAN)
		{
				board_slp_enableKSxPwr();
				mchp_xec_ecia_girq_src_clr(MCHP_GIRQ21_ID, MCHP_KEYSCAN_GIRQ_POS);
				mchp_xec_ecia_girq_src_en(MCHP_GIRQ21_ID, MCHP_KEYSCAN_GIRQ_POS);
		}

		/* TODO: enable devices (SysTick, ADC, LPC/eSPI, PECI, VREF_VTT etc.) */
		slp_i2c_block_enable();
		ESPI_IOM_REGS->ACTV = 1;
		ESPI_IOM_REGS->PCBINH[0] = 0;
		ESPI_IOM_REGS->PCBINH[1] = 0;
		/* restore UART */
		if (_s_blkActFlag & _BLK_ACT_FLAG_UART0)
				UART0->ACTV = 1;
		// if (_s_blkActFlag & _BLK_ACT_FLAG_UART1)
		// 		UART1->ACTV = 1;
		if (_s_blkActFlag & _BLK_ACT_GIRQ15_UART0)
				mchp_xec_ecia_girq_src_en(MCHP_GIRQ15_ID, 0);
		// if (_s_blkActFlag & _BLK_ACT_GIRQ15_UART1)
		// 		mchp_xec_ecia_girq_src_en(MCHP_GIRQ15_ID, 1);

		/* restore SysTick */
		if (_s_blkActFlag & _BLK_ACT_SYSTICK) {
			slp_systick_resume();
		}

		/* enable ESPI_RST interrupt */
		ESPI_IOM_REGS->ERIE = 1;
		mchp_xec_ecia_girq_src_en(MCHP_GIRQ19_ID, MCHP_ESPI_RESET_GIRQ_POS); // GIRQ19, bit7: eSPI_RESET
		slp_pcr_blkAllWakeup();
		slp_rtosTimer_Enable(_s_rtosTimer_prld);
		LOG_DBG("System wakeup !!!");

#ifdef EC_DEBUG_LED
		EC_DEBUG_LED(1);  /* Turn on EC_DBG indicate exiting sleep mode */
#endif
		ret = true;
		irq_unlock(key);
	}
	return ret;
}





