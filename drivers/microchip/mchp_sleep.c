/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include <mchp_sleep.h>
#include <soc.h>
#include <zephyr/arch/arm/aarch32/cortex_m/cmsis.h>
#include <zephyr/drivers/interrupt_controller/intc_mchp_xec_ecia.h>
static uintptr_t pcr_regbase = DT_REG_ADDR(DT_NODELABEL(pcr));
static uintptr_t rtimer_regsbase = DT_REG_ADDR(DT_NODELABEL(rtimer));
static uintptr_t htimer0_regsbase = DT_REG_ADDR(DT_NODELABEL(hibtimer0));
static uintptr_t htimer1_regsbase = DT_REG_ADDR(DT_NODELABEL(hibtimer1));
static uintptr_t i2c0_regsbase = DT_REG_ADDR(DT_NODELABEL(i2c_smb_0));
static uintptr_t i2c1_regsbase = DT_REG_ADDR(DT_NODELABEL(i2c_smb_1));
static uintptr_t i2c2_regsbase = DT_REG_ADDR(DT_NODELABEL(i2c_smb_2));
static uintptr_t i2c3_regsbase = DT_REG_ADDR(DT_NODELABEL(i2c_smb_3));

/**
 * @brief Set processor clock divider.
 *
 * @param clkDid Processor clock divider.
 */
void slp_pcr_setProcessorClkDid(SLP_PCR_EM_CPU_CLK_DIVIDER clkDid)
{
	struct pcr_regs *pcr = (struct pcr_regs *)pcr_regbase;
	pcr->PROC_CLK_CTRL = clkDid;
}

/**
 * @brief Get processor clock divider.
 *
 * @param clkDid Processor clock divider.
 */
SLP_PCR_EM_CPU_CLK_DIVIDER slp_pcr_getProcessorClkDid()
{
	struct pcr_regs *pcr = (struct pcr_regs *)pcr_regbase;
	return (SLP_PCR_EM_CPU_CLK_DIVIDER)pcr->PROC_CLK_CTRL;
}

/**
 * @brief Enter target sleep mode.
 *
 * @param mode sleep mode, 0 is light, 1 is heavy.
 */
void slp_pcr_setTargetSleepMode(SLP_PCR_EM_SLEEP_MODE mode)
{
	struct pcr_regs *pcr = (struct pcr_regs *)pcr_regbase;
	if(mode == SLP_SYSTEM_LIGHT_SLEEP) {
	pcr->SYS_SLP_CTRL &= ~MCHP_PCR_SYS_SLP_CTRL_SLP_HEAVY;
	} else {
	pcr->SYS_SLP_CTRL |= MCHP_PCR_SYS_SLP_CTRL_SLP_HEAVY;
	}
}

/**
 * @brief Set all block idle.
 */
void slp_pcr_blkAllIdle()
{
	/* Nees to set SLEEP_ALL = 1
	 * Compare to only set each block to 1'b1, also set this bit
	 * to 1 can casue ~3mA additional power reduce on VTR_REG.
	 */
	struct pcr_regs *pcr = (struct pcr_regs *)pcr_regbase;
	pcr->SYS_SLP_CTRL |= MCHP_PCR_SYS_SLP_CTRL_SLP_ALL;

	pcr->SLP_EN[1] = 0xFFFFFFFF;
	pcr->SLP_EN[2] = 0xFFFFFFFF;
	pcr->SLP_EN[3] = 0xFFFFFFFF;
	pcr->SLP_EN[4] = 0xFFFFFFFF;
}

/**
 * @brief Wait for block idle.
 * 
 * @retval True if successful.
 */
bool slp_pcr_wait4AssertedBlkIdle()
{
	struct pcr_regs *pcr = (struct pcr_regs *)pcr_regbase;
	for (uint32_t d = 0; d < 0xFF00; d++) {
		for(uint8_t c = 0; c < 0x20; c++) {
			__NOP(); __NOP();
		}

		if (!(pcr->CLK_REQ[0] & pcr->SLP_EN[0]) && 
			!(pcr->CLK_REQ[1] & (pcr->SLP_EN[1] & ~(1ul << MCHP_PCR1_CPU_POS))) &&
			!(pcr->CLK_REQ[2] & pcr->SLP_EN[2]) &&
			!(pcr->CLK_REQ[3] & pcr->SLP_EN[3]) &&
			!(pcr->CLK_REQ[4] & pcr->SLP_EN[4]) ) {

			return true;
		}
	}

	return false;
}

/**
 * @brief Wake block from idle status.
 */
void slp_pcr_blkAllWakeup()
{
	struct pcr_regs *pcr = (struct pcr_regs *)pcr_regbase;
	pcr->SLP_EN[1] = 0;
	pcr->SLP_EN[2] = 0;
	pcr->SLP_EN[3] = 0;
	pcr->SLP_EN[4] = 0;
	
	pcr->SYS_SLP_CTRL &= ~ MCHP_PCR_SYS_SLP_CTRL_SLP_ALL;
	
	/* check OSC Lock Status */
	while ( (pcr->OSC_ID & MCHP_PCR_OSC_ID_PLL_LOCK) == 0 );
}

/**
 * @brief Enable rtos timer halt.
 */
void slp_rtosTimer_halt_set(void)
{
	struct rtmr_regs *RTOS = (struct rtmr_regs *)rtimer_regsbase;
	RTOS->CTRL |= MCHP_RTMR_CTRL_FW_HALT_EN;
}

/**
 * @brief Disable rtos timer halt.
 */
void slp_rtosTimer_halt_clear(void)
{
	struct rtmr_regs *RTOS = (struct rtmr_regs *)rtimer_regsbase;
	RTOS->CTRL &= ~MCHP_RTMR_CTRL_FW_HALT_EN;
}

/**
 * @brief Disable rtos timer, so ec won't wake by timer.
 */
void slp_rtosTimer_disable(void)
{
	struct rtmr_regs *RTOS = (struct rtmr_regs *)rtimer_regsbase;
	RTOS->CTRL = 0;
	/* GIRQ23 bit10: RTOS_TIMER */
	mchp_xec_ecia_girq_src_dis(MCHP_GIRQ23_ID, 10);
}

/**
 * @brief Enable rtos timer.
 *
 * @param u32Preload Timer pre-load for the counter.
 */
void slp_rtosTimer_Enable(uint32_t u32Preload)
{
	struct rtmr_regs *RTOS = (struct rtmr_regs *)rtimer_regsbase;
	RTOS->CTRL = 0;
	RTOS->CTRL |= MCHP_RTMR_CTRL_BLK_EN;;

	RTOS->PRLD = u32Preload; // Timer reload value
	RTOS->CNT = RTOS->PRLD;

	/* GIRQ23 bit10: RTOS_TIMER */
	mchp_xec_ecia_girq_src_en(MCHP_GIRQ23_ID, 10);

	RTOS->CTRL |= MCHP_RTMR_CTRL_AUTO_RELOAD;
	RTOS->CTRL |= MCHP_RTMR_CTRL_START;
}

/**
 * @brief Read rtos timer preload register.
 *
 * @retval Preload register.
 */
uint32_t slp_rtosTimer_read_prld(void)
{
	struct rtmr_regs *RTOS = (struct rtmr_regs *)rtimer_regsbase;
	return RTOS->PRLD;
}

/**
 * @brief Disable hiber timer.
 *
 * @param channel Hiber timer channel.
 */
void slp_hiberTimer_disable( uint8_t channel )             // channel# = 0,1
{
	struct htmr_regs *HTM0 = (struct htmr_regs *)htimer0_regsbase;
	struct htmr_regs *HTM1 = (struct htmr_regs *)htimer1_regsbase;
	if(channel == HTM_100msCHANNEL) {
		HTM0->PRLD = 0;
	}
	else {
		HTM1->PRLD = 0;
	}
	mchp_xec_ecia_girq_src_dis(MCHP_GIRQ23_ID, 16 + channel); // Disable Hiber Timer INTR
}

/**
 * @brief Enable hiber timer.
 *
 * @param channel Hiber timer channel.
 * @param base Hiber timer preload.
 */
void slp_hiberTimer_enable( uint8_t channel, uint16_t base )   // channel# = 0,1
{
	struct htmr_regs *HTM0 = (struct htmr_regs *)htimer0_regsbase;
	struct htmr_regs *HTM1 = (struct htmr_regs *)htimer1_regsbase;
	if (channel == HTM_100msCHANNEL) {
		do {
			HTM0->PRLD = base;
		} while (HTM0->CNT != base);
	} 
	else if (channel == HTM_1msCHANNEL)
	{
		do {
			HTM1->PRLD = base;
		} while (HTM1->CNT != base);
	}
	else {
		return;
	}
    mchp_xec_ecia_girq_src_en(MCHP_GIRQ23_ID, 16 + channel);          // Enable Hiber Timer INTR
}

/**
 * @brief Get systick enable status.
 *
 * @retval Systick enable status.
 */
bool slp_systick_isEnabled(void)
{
	return (SysTick->CTRL & (1u << SysTick_CTRL_ENABLE_Pos)) ? true : false;
}

/**
 * @brief Halt systick.
 */
void slp_systick_halt(void)
{
	SysTick->CTRL &= ~ ((1u << SysTick_CTRL_ENABLE_Pos) | (1u << SysTick_CTRL_TICKINT_Msk));
}

/**
 * @brief Resume systick.
 */
void slp_systick_resume(void)
{
	SysTick->CTRL |= ((1u << SysTick_CTRL_ENABLE_Pos) | (1u << SysTick_CTRL_TICKINT_Msk));
}

/**
 * @brief Disable i2c block.
 */
void slp_i2c_block_disable(void)
{
	struct i2c_smb_regs *I2C0_REGS = (struct i2c_smb_regs *)i2c0_regsbase;
	struct i2c_smb_regs *I2C1_REGS = (struct i2c_smb_regs *)i2c1_regsbase;
	struct i2c_smb_regs *I2C2_REGS = (struct i2c_smb_regs *)i2c2_regsbase;
	struct i2c_smb_regs *I2C3_REGS = (struct i2c_smb_regs *)i2c3_regsbase;
	I2C0_REGS->CFG &= ~MCHP_I2C_SMB_CFG_ENAB;
	I2C1_REGS->CFG &= ~MCHP_I2C_SMB_CFG_ENAB;
	I2C2_REGS->CFG &= ~MCHP_I2C_SMB_CFG_ENAB;
	I2C3_REGS->CFG &= ~MCHP_I2C_SMB_CFG_ENAB;
}

/**
 * @brief Enable i2c block.
 */
void slp_i2c_block_enable(void)
{
	struct i2c_smb_regs *I2C0_REGS = (struct i2c_smb_regs *)i2c0_regsbase;
	struct i2c_smb_regs *I2C1_REGS = (struct i2c_smb_regs *)i2c1_regsbase;
	struct i2c_smb_regs *I2C2_REGS = (struct i2c_smb_regs *)i2c2_regsbase;
	struct i2c_smb_regs *I2C3_REGS = (struct i2c_smb_regs *)i2c3_regsbase;
	I2C0_REGS->CFG |= MCHP_I2C_SMB_CFG_ENAB;
	I2C1_REGS->CFG |= MCHP_I2C_SMB_CFG_ENAB;
	I2C2_REGS->CFG |= MCHP_I2C_SMB_CFG_ENAB;
	I2C3_REGS->CFG |= MCHP_I2C_SMB_CFG_ENAB;
}

/**
 * @brief Disable all gpio interrupt.
 */
void slp_dis_all_gpio_girq(void)
{
		mchp_xec_ecia_girq_group_src_dis(MCHP_GIRQ08_ID);
		mchp_xec_ecia_girq_group_src_dis(MCHP_GIRQ09_ID);
		mchp_xec_ecia_girq_group_src_dis(MCHP_GIRQ10_ID);
		mchp_xec_ecia_girq_group_src_dis(MCHP_GIRQ11_ID);
		mchp_xec_ecia_girq_group_src_dis(MCHP_GIRQ12_ID);
		mchp_xec_ecia_girq_group_src_dis(MCHP_GIRQ26_ID);
}

/**
 * @brief Enable all gpio interrupt.
 */
void slp_en_all_gpio_girq(void)
{
		mchp_xec_ecia_girq_group_src_clr(MCHP_GIRQ08_ID);
		mchp_xec_ecia_girq_group_src_clr(MCHP_GIRQ09_ID);
		mchp_xec_ecia_girq_group_src_clr(MCHP_GIRQ10_ID);
		mchp_xec_ecia_girq_group_src_clr(MCHP_GIRQ11_ID);
		mchp_xec_ecia_girq_group_src_clr(MCHP_GIRQ12_ID);
		mchp_xec_ecia_girq_group_src_clr(MCHP_GIRQ26_ID);
		mchp_xec_ecia_girq_group_src_en(MCHP_GIRQ08_ID);
		mchp_xec_ecia_girq_group_src_en(MCHP_GIRQ09_ID);
		mchp_xec_ecia_girq_group_src_en(MCHP_GIRQ10_ID);
		mchp_xec_ecia_girq_group_src_en(MCHP_GIRQ11_ID);
		mchp_xec_ecia_girq_group_src_en(MCHP_GIRQ12_ID);
		mchp_xec_ecia_girq_group_src_en(MCHP_GIRQ26_ID);
}