/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#ifndef __MCHP_SLEEP_H__
#define __MCHP_SLEEP_H__
#include <zephyr/kernel.h>
typedef enum
{
    SLP_SYSTEM_LIGHT_SLEEP = 0,
    SLP_SYSTEM_HEAVY_SLEEP = 1,
} SLP_PCR_EM_SLEEP_MODE;
typedef enum
{
    SLP_PCR_CPU_CLK_DIVIDE_1 = 1,
    SLP_PCR_CPU_CLK_DIVIDE_2 = 2,
    SLP_PCR_CPU_CLK_DIVIDE_3 = 3,
    SLP_PCR_CPU_CLK_DIVIDE_4 = 4,
    SLP_PCR_CPU_CLK_DIVIDE_16 = 16,
    SLP_PCR_CPU_CLK_DIVIDE_48 = 48
} SLP_PCR_EM_CPU_CLK_DIVIDER;
/* +-------------------------------+                                        */
/* | Hibernation Timer             |                                        */
/* +-------------------------------+                                        */
#define     HTM_100msCHANNEL     0      // 100ms base Timer INTR, runs always
#define     HTM_1msCHANNEL       1      //  1 ms base Timer INTR, task depend

/* Set processor clock divider */
void slp_pcr_setProcessorClkDid(SLP_PCR_EM_CPU_CLK_DIVIDER clkDid);
/* Get processor clock divider */
SLP_PCR_EM_CPU_CLK_DIVIDER slp_pcr_getProcessorClkDid(void);
/* Enter target sleep mode */
void slp_pcr_setTargetSleepMode(SLP_PCR_EM_SLEEP_MODE mode);
/* Set all block idle */
void slp_pcr_blkAllIdle(void);
/* Wake block from idle status */
void slp_pcr_blkAllWakeup(void);
/* Wait for block idle */
bool slp_pcr_wait4AssertedBlkIdle(void);
/* Disable rtos timer, so ec won't wake by timer */
void slp_rtosTimer_disable(void);
/* Enable rtos timer */
void slp_rtosTimer_Enable(uint32_t u32Preload);
/* Read rtos timer preload register */
uint32_t slp_rtosTimer_read_prld(void);
/* Enable rtos timer halt */
void slp_rtosTimer_halt_set(void);
/* Disable rtos timer halt. */
void slp_rtosTimer_halt_clear(void);
/* Disable hiber timer */
void slp_hiberTimer_disable(uint8_t channel);
/* Enable hiber timer */
void slp_hiberTimer_enable(uint8_t channel, uint16_t base);
/* Get systick enable status */
bool slp_systick_isEnabled(void);
/* Halt systick */
void slp_systick_halt(void);
/* Resume systick */
void slp_systick_resume(void);
/* Disable i2c block */
void slp_i2c_block_disable(void);
/* Enable i2c block */
void slp_i2c_block_enable(void);
/* Disable all gpio interrupt */
void slp_dis_all_gpio_girq(void);
/* Enable all gpio interrupt */
void slp_en_all_gpio_girq(void);
#endif // end of __MCHP_SLEEP_H__
