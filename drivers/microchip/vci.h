/*
 * Copyright (c) 2020 Intel Corporation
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

/**
 * @brief VBAT-powered control interface APIs.
 *
 */

#ifndef __VCI_H__
#define __VCI_H__

/* VCI wake reason requires following pin connections to EC HW
 * VCI_IN0     - Power button input to EC
 * VCI_IN1     - Battery ID
 * VCI_OVRD_IN - Buck boost charger output
 *
 * VCI_IN0     - Power button output towards PCH
 */
enum vci_wake_source {
	VCI_UNKNOWN,
	VCI_POWER_BUTTON,
	VCI_BATTERY,
	VCI_AC,
	VCI_RTC,
};

/**
 * @brief Enable VBAT-powered HW.
 *
 * This does arm VCI block shown in Figure 41-2 for microchip hw, which allow
 * to wake the platform even if FW is not running.
 *
 * This enables only the wake sources supported.
 */
void vci_enable(void);

/**
 * @brief Disable VBAT-powered HW.
 */
void vci_disable(void);

/**
 * @brief Get VBAT-powered control interface wake source.
 *
 * @retval the source that trigger the wake.
 */
enum vci_wake_source vci_wake_reason(void);

/**
 * @brief Disable battery-powered gpio so they can be used as regular gpios.
 *
 */
void bgpo_disable(void);

/**
 * @brief Get value of VCI_OVRD_IN bit
 *
 * @retval value of VCI_OVRD_IN pin
 */
int vci_get_ovrd_in(void);

#endif /* __VCI_H__ */
