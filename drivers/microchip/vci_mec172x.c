/*
 * Copyright (c) 2021 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
© [2024] Microchip Technology Inc. and its subsidiaries

Subject to your compliance with the terms and conditions of the license 
agreement accompanying this software, you may use this Microchip software 
and any derivatives exclusively with Microchip products. You are responsible 
for complying with third party license terms applicable to your use of 
third party software (including open source software) that may accompany 
this Microchip software. 

THE SOFTWARE IS “AS IS.” NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, 
APPLY TO THIS SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT, 
MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT WILL MICROCHIP 
BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, INCIDENTAL OR CONSEQUENTIAL LOSS, 
DAMAGE, COST OR EXPENSE OF ANY KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER 
CAUSED, EVEN IF MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP’S TOTAL LIABILITY ON 
ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT EXCEED AMOUNT OF FEES, IF ANY, YOU PAID 
DIRECTLY TO MICROCHIP FOR THIS SOFTWARE.
*/

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include "board.h"
#include "vci.h"
#include "soc.h"

#ifdef CONFIG_SOC_MEC172X_NSZ
/* Set bits 0,1 and 2 to enable BGPO0, BGPO1 and BGPO2 */
#define BGPO_EN_MASK	0x7U
#else
/* Set bits 0-4 to enable BGPO0-BGPO5 */
#define BGPO_EN_MASK	0x3FU
#endif

static uintptr_t vci_regbase = DT_REG_ADDR(DT_NODELABEL(vci0));
static uintptr_t wktmr_regbase = DT_REG_ADDR(DT_NODELABEL(weektmr0));

/* VCI.Config bit[7] does not exist on MEC172x
 * Empty implementations for now to avoid app changes
 */



int vci_get_ovrd_in(void)
{
#if defined(CONFIG_MAX_PL_RATING_TEST) && \
		defined(CONFIG_STATIC_SYSPL_SETTING)
	return 1;
#endif

#if defined(CONFIG_USER_BOARD_CONFIG)
	if (is_board_config_enabled(BOARD_BYPASS_CHARGER)) {
		return 1;
	}
#endif

	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;
	return (VCI_REGS->CONFIG & MCHP_VCI_VCI_OVRD_IN_HI ? 1 : 0);

}

void vci_enable(void)
{
}

void vci_disable(void)
{
}

enum vci_wake_source vci_wake_reason(void)
{
	struct vci_regs *VCI_REGS = (struct vci_regs *)vci_regbase;

	if (VCI_REGS->CONFIG & MCHP_VCI_CFG_IN0_HI) {
		return VCI_POWER_BUTTON;
	} else if (VCI_REGS->CONFIG & MCHP_VCI_CFG_IN1_HI) {
		return VCI_BATTERY;
	} else if (VCI_REGS->CONFIG & MCHP_VCI_VCI_OVRD_IN_HI) {
		return VCI_AC;
	}

	return VCI_UNKNOWN;
}

void bgpo_disable(void)
{
	struct wktmr_regs *regs = (struct wktmr_regs *)wktmr_regbase;

	uint32_t data = regs->BGPO_PWR;
	/* Clear mask to disable BGPO */
	data &= ~(BGPO_EN_MASK);
	regs->BGPO_PWR = data;
}

