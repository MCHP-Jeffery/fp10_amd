/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __MD_RTC_H__
#define __MD_RTC_H__

#include <zephyr/kernel.h>
#include "u_time.h"

typedef void (*pfn_rtc_isr_t)(void);

/* Init rtc service */
void md_rtc_init( pfn_rtc_isr_t handler );

/* Get RTC now time */
T_UNIX_TIMESTAMP md_rtc_getUnixTs( void );

/* Set RTC time */
void md_rtc_set(T_UNIX_TIMESTAMP ts);

/* Set RTC alarm */
bool md_rtc_setAlarm(uint32_t u32Sec);

/* Clear RTC alarm */
void md_rtc_clearAlarm( void );

#define HAS_RTC_WAKE_BIT(idx, val) ( IRQ21_IDX == (idx) && ((1ul << 8) | (val)) )

#define RTC_OPS_ALARM_INTERRUPT_ENABLE  5

#endif // end of __MD_RTC_H__

