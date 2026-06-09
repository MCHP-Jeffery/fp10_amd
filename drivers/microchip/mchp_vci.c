/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */
#include <zephyr/kernel.h>
#include "mchp_vci.h"
#include "soc.h"
#include "f_bram.h"
#include "gpio_ec.h"
#include "board_config.h"
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(vci, CONFIG_PWRMGT_LOG_LEVEL);
/* Set bits 0,1,2,3,4 and 5 to enable BGPO0, BGPO1 and BGPO2 */
#define BGPO_EN_MASK	(0x3F)
static uintptr_t wktmr_regbase = DT_REG_ADDR(DT_NODELABEL(weektmr0));
#ifdef CONFIG_VCI
#ifdef CONFIG_SOC_SERIES_MEC172X
static uintptr_t vci_regbase = DT_REG_ADDR(DT_NODELABEL(vci0));
#endif
void md_vci_outHigh()
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	/* VCI_OUT high */
	VCI_REGS->CONFIG |= cbit(10); // VCI_FW_CNTRL
	VCI_REGS->CONFIG |= cbit(11); // FW_EXT
}

void md_vci_outLow()
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	f_bram_setSig(F_BRAM_VCI_BOOT_SIGNATURE);

	/* VCI_OUT low */
	VCI_REGS->CONFIG |= cbit(10);  // VCI_FW_CNTRL
	VCI_REGS->CONFIG &= ~cbit(11); // FW_EXT
}

void md_vci_inputEnable(uint8_t u8ie)
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	VCI_REGS->INPUT_EN &= 0xFFFFFF80;
	VCI_REGS->INPUT_EN |= (uint32_t)(u8ie & 0x7F);
}

void md_vci_latchEnable(uint8_t u8ie)
{

#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	VCI_REGS->LATCH_EN &= 0xFFFFFF80;
	VCI_REGS->LATCH_EN |= (uint32_t)(u8ie & 0x7F);
}

void md_vci_latchReset(uint8_t u8ie)
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	VCI_REGS->LATCH_RST &= 0xFFFFFF80;
	VCI_REGS->LATCH_RST |= (uint32_t)(u8ie & 0x7F);
}

/*
 * VCI by default low active
 * Flip polarity for high active pins
 */
void md_vci_polarity(uint8_t u8pol)
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	VCI_REGS->POLARITY &= 0xFFFFFF80;
	VCI_REGS->POLARITY |= (uint32_t)(u8pol & 0x7F);
}

/*
 * VCI by default low active
 * Flip polarity for low active pins
 */
void md_vci_polarity_reset(uint8_t u8pol)
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	VCI_REGS->POLARITY &= 0xFFFFFF80;
	VCI_REGS->POLARITY &= ~(uint32_t)(u8pol & 0x7F);
}

uint8_t md_vci_inputs()
{
#ifdef CONFIG_SOC_SERIES_MEC172X
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
#endif
	return (uint8_t)(VCI_REGS->CONFIG & 0x7F);
}


#endif

void md_vci_set_alt_func_to_gpio(void)
{
	gpio_alt_fun_configure_pin(EC_GPIO_161, MCHP_GPIO);
	gpio_alt_fun_configure_pin(EC_GPIO_162, MCHP_GPIO);
}

void bgpo_disable(void)
{
	struct wktmr_regs *regs = (struct wktmr_regs *)wktmr_regbase;

	uint32_t data = regs->BGPO_PWR;
	/* Clear mask to disable BGPO */
	data &= ~(BGPO_EN_MASK);
	regs->BGPO_PWR = data;
}

void bgpo_enable(uint8_t bgpoNum)
{
	struct wktmr_regs *regs = (struct wktmr_regs *)wktmr_regbase;

	/* Check if bgpo number overflow */
	if (bgpoNum > 5)
		return;

	uint32_t data = regs->BGPO_PWR;
	/* set mask to enable BGPO */
	data |= (1 << bgpoNum);
	regs->BGPO_PWR = data;
}

void bgpo_output(uint8_t bgpoNum, bool status)
{
	struct wktmr_regs *regs = (struct wktmr_regs *)wktmr_regbase;

	/* Check if bgpo number overflow */
	if (bgpoNum > 5)
		return;

	uint32_t data = regs->BGPO_DATA;
	if (status)
		data |= (1 << bgpoNum);
	else
		data &= ~(1 << bgpoNum);
}