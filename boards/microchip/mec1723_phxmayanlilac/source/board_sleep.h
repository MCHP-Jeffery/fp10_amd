/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __BOARD_SLEEP_H__
#define __BOARD_SLEEP_H__

#include <zephyr.h>
#include <mchp_sleep.h>
#define APP_WAIT_BEFORE_EC_LOW_PWR  90

#define _GIRQ_ENCODE(x)     (0xA0 | ((x) - 8))
#define _isGIRQ_IDX(x)      (0xA0 == (0xA0 & (x)))
#define _GIRQ_IDX(x)        (0x1F & (x))
#define KSI_GIRQ_INIT_LIST                                                       \
/*     GIRQ group     ,    bit ,    NET NAME,            Interrupt handler    */ \
    { _GIRQ_ENCODE(11),    15 }, /* SMSC_KSI_0           (none)               */ \
    { _GIRQ_ENCODE(11),    16 }, /* SMSC_KSI_1           (none)               */ \
    { _GIRQ_ENCODE(11),    17 }, /* SMSC_KSI_2           (none)               */ \
    { _GIRQ_ENCODE(11),    22 }, /* SMSC_KSI_3           (none)               */ \
    { _GIRQ_ENCODE(11),    23 }, /* SMSC_KSI_4           (none)               */ \
    { _GIRQ_ENCODE(11),    24 }, /* SMSC_KSI_5           (none)               */ \
    { _GIRQ_ENCODE(11),    25 }, /* SMSC_KSI_6           (none)               */ \
    { _GIRQ_ENCODE(11),    26 }, /* SMSC_KSI_7           (none)               */ \
    {0,                     0 }
/* shut down the EC blocks and prepare to enter sleep mode */
void board_slp_Sleep(SLP_PCR_EM_SLEEP_MODE mode, uint16_t duration);
/* resume the EC blocks and prepare to wake up from sleep mode */
bool board_slp_Wakeup(void);
/* disable the KBC wakeup */
void board_slp_disableKSxWakeup(void);
/* enable the KBC wakeup */
void board_slp_enableKSxWakeup(void);
/* Wake up from keyboard from S0i3 */
void board_slp_wake_up_from_kb(void);

#endif // end of __BOARD_SLEEP_H__

