/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "mchp_rtc.h"
#include "soc.h"
#include "dev_utility.h"
#include <zephyr/drivers/interrupt_controller/intc_mchp_xec_ecia.h>
#include "board_sleep.h"
static pfn_rtc_isr_t pfn_rts_isr;
static uintptr_t rtc_regbase = DT_REG_ADDR(DT_NODELABEL(rtc0));

static void rtc_isr(void)
{
	if (pfn_rts_isr) {
		pfn_rts_isr();
	}
}

/**
 * @brief Init rtc service.
 *
 * @param handler RTC alarm handler.
 */
void md_rtc_init(pfn_rtc_isr_t handler)
{
	pfn_rts_isr = handler;
	IRQ_CONNECT(DT_IRQ_BY_NAME(DT_NODELABEL(rtc0), rtc, irq),
				DT_IRQ_BY_NAME(DT_NODELABEL(rtc0), rtc, priority),
				rtc_isr,
				NULL,
				0);
	irq_enable(DT_IRQ_BY_NAME(DT_NODELABEL(rtc0), rtc, irq));
	struct rtc_regs *RTC = (struct rtc_regs *)rtc_regbase;
	/* soft reset the RTC module */
	RTC->CONTROL |= MCHP_RTC_CTRL_SRST;

	// Setting hour format to 24 hour mode & configure data mode of RTC 
	// Bit[6:4]: DIVISION_CHAIN_SELECT = 010b
	// Bit[3:0]: RATE_SELECT = 0, Never Triggered
	RTC->REGA = c8bit(0010, 0000);

	// Setting hour format to 24 hour mode & configure data mode of RTC 
	// Bit[5]: ALARM_INTERRUPT_ENABLE = 0
	// Bit[2]: DATA_MOTE = 1, set Data Mode to binary
	// Bit[1]: HOUR_FORMAT_24_12= 1, set 24-Hour Format for Hours and Hours Alarm registers.
	//         24-Hour format keeps the AM/PM bit off, with value range 0-23.     R  
	RTC->REGB = c8bit(0000, 0110);

	/* Enable RTC Block */
	RTC->CONTROL |= MCHP_RTC_CTRL_BLK_EN;	 // Enable RTC in RTC Control Registers
	/* Register Alarm ISR */

}

/**
 * @brief Get RTC now time.
 *
 * @retval RTC now timestamp.
 */
T_RTC_TIMESTAMP md_rtc_now()
{
	struct rtc_regs *RTC = (struct rtc_regs *)rtc_regbase;
	T_RTC_TIMESTAMP rtc1, rtc2;
	do {
		rtc1.u16year = 2000 + RTC->YEAR;
		rtc1.u8mon = RTC->MONTH;
		rtc1.u8day = RTC->DAY_OF_MONTH;
		rtc1.u8hrs = RTC->HOURS;
		rtc1.u8min = RTC->MINUTES;
		rtc1.u8sec = RTC->SECONDS;

		rtc2.u16year = 2000 + RTC->YEAR;
		rtc2.u8mon = RTC->MONTH;
		rtc2.u8day = RTC->DAY_OF_MONTH;
		rtc2.u8hrs = RTC->HOURS;
		rtc2.u8min = RTC->MINUTES;
		rtc2.u8sec = RTC->SECONDS;
	} while (rtc1.u16year != rtc2.u16year || 
			 rtc1.u8mon != rtc2.u8mon || 
			 rtc1.u8day != rtc2.u8day || 
			 rtc1.u8hrs != rtc2.u8hrs || 
			 rtc1.u8min != rtc2.u8min || 
			 rtc1.u8sec != rtc2.u8sec );

	return rtc1;
}

/**
 * @brief Get unix timestamp.
 *
 * @retval Unix timestamp.
 */
T_UNIX_TIMESTAMP md_rtc_getUnixTs()
{
	T_RTC_TIMESTAMP now = md_rtc_now();
	return u_time_rtc2unix(&now);
}

/**
 * @brief Set RTC time.
 *
 * @param ts Unix timestamp.
 */
void md_rtc_set(T_UNIX_TIMESTAMP ts)
{
	struct rtc_regs *RTC = (struct rtc_regs *)rtc_regbase;
	T_RTC_TIMESTAMP rtc = u_time_unix2rtc(ts);

	RTC->CONTROL &= ~MCHP_RTC_CTRL_BLK_EN;

	RTC->YEAR = rtc.u16year >= 2000 ? rtc.u16year - 2000 : 0;
	RTC->MONTH = rtc.u8mon;
	RTC->DAY_OF_MONTH = rtc.u8day;
	RTC->HOURS = rtc.u8hrs;
	RTC->MINUTES = rtc.u8min;
	RTC->SECONDS = rtc.u8sec;

	RTC->CONTROL |= MCHP_RTC_CTRL_BLK_EN;
}

/**
 * @brief Set RTC alarm.
 *
 * @param u32Sec Alarm second.
 * 
 * @retval True if successful.
 */
bool md_rtc_setAlarm(uint32_t u32Sec)
{
	uint8_t dummy = 0;
	struct rtc_regs *RTC = (struct rtc_regs *)rtc_regbase;
	if (u32Sec <= 1 || !(RTC->CONTROL & MCHP_RTC_CTRL_BLK_EN) || u32Sec >= 86400)
		return false;

	mchp_xec_ecia_girq_src_dis(MCHP_GIRQ21_ID, MCHP_RTC_GIRQ_POS); // RTC ALARM

	T_RTC_TIMESTAMP now = md_rtc_now();
	T_RTC_TIMESTAMP alarm = u_time_unix2rtc(u32Sec + u_time_rtc2unix(&now));

	RTC->SEC_ALARM = alarm.u8sec;
	RTC->MIN_ALARM = alarm.u8min;
	RTC->HOURS_ALARM  = alarm.u8hrs;

	RTC->REGD = 0;
	RTC->WEEK_ALARM = 0xFF;

	RTC->REGB |= (1 << RTC_OPS_ALARM_INTERRUPT_ENABLE);
	RTC->CONTROL |= MCHP_RTC_CTRL_ALARM_EN;
	dummy = RTC->REGC; // Read REGC so IRQ21 bit 8 can be cleared
	mchp_xec_ecia_girq_src_clr(MCHP_GIRQ21_ID, MCHP_RTC_GIRQ_POS);
	mchp_xec_ecia_girq_src_en(MCHP_GIRQ21_ID, MCHP_RTC_GIRQ_POS);  // RTC ALARM

	return true;
}

/**
 * @brief Clear RTC alarm.
 */
void md_rtc_clearAlarm()
{
	uint8_t dummy = 0;
	struct rtc_regs *RTC = (struct rtc_regs *)rtc_regbase;
	mchp_xec_ecia_girq_src_dis(MCHP_GIRQ21_ID, MCHP_RTC_GIRQ_POS); // RTC ALARM
	dummy = RTC->REGC;	// Read REGC to clear interrupts
	mchp_xec_ecia_girq_src_clr(MCHP_GIRQ21_ID, MCHP_RTC_GIRQ_POS);

	RTC->REGB &= ~(1 << RTC_OPS_ALARM_INTERRUPT_ENABLE);
	RTC->CONTROL &= ~MCHP_RTC_CTRL_ALARM_EN;
}
