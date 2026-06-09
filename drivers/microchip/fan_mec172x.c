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

#include <zephyr/kernel.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#ifdef CONFIG_SHELL
#include <zephyr/shell/shell.h>
#include "app_srambar.h"
#endif
#include "gpio_ec.h"
#include "board_config.h"
#include "fan.h"

LOG_MODULE_REGISTER(fan_mec172x, CONFIG_FAN_LOG_LEVEL);

/*
 * PWM channel uses main clock frequency i.e. 48 MHz.
 * For desired frequency of 60 kHz, division should be:
 *
 * division = main clock freq / desired freq.
 *          = 48 MHz / 60 kHz = 800.
 *
 * PWM Duty cycle = pulse width / period.
 *
 * To calculate duty cycle in percentage, multiplier should be:
 * multiplier = division / 100
 *            = 800 / 100 = 8.
 */
#define	PWM_FREQ_MULT		8

#define MAX_DUTY_CYCLE		100u

#define DT_PWM_INST(x)		DT_NODELABEL(pwm##x)
#define DT_TACH_INST(x)		DT_NODELABEL(tach##x)

#define	PWM_DEV_LIST_SIZE	(PWM_CH_01 + 1)
#define	TACH_DEV_LIST_SIZE	(TACH_CH_01 + 1)

static const struct device *pwm_dev[PWM_DEV_LIST_SIZE];
static const struct device *tach_dev[TACH_DEV_LIST_SIZE];

static struct fan_dev fan_table[] = {
	{ PWM_CH_00,	TACH_CH_00	},
	{ PWM_CH_01,	TACH_CH_01	},
};

static void init_pwm_devices(void)
{
#if DT_NODE_HAS_STATUS(DT_PWM_INST(0), okay)
	pwm_dev[PWM_CH_00] = DEVICE_DT_GET(DT_PWM_INST(0));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(1), okay)
	pwm_dev[PWM_CH_01] = DEVICE_DT_GET(DT_PWM_INST(1));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(2), okay)
	pwm_dev[PWM_CH_02] = DEVICE_DT_GET(DT_PWM_INST(2));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(3), okay)
	pwm_dev[PWM_CH_03] = DEVICE_DT_GET(DT_PWM_INST(3));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(4), okay)
	pwm_dev[PWM_CH_04] = DEVICE_DT_GET(DT_PWM_INST(4));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(5), okay)
	pwm_dev[PWM_CH_05] = DEVICE_DT_GET(DT_PWM_INST(5));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(6), okay)
	pwm_dev[PWM_CH_06] = DEVICE_DT_GET(DT_PWM_INST(6));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(7), okay)
	pwm_dev[PWM_CH_07] = DEVICE_DT_GET(DT_PWM_INST(7));
#endif
#if DT_NODE_HAS_STATUS(DT_PWM_INST(8), okay)
	pwm_dev[PWM_CH_08] = DEVICE_DT_GET(DT_PWM_INST(8));
#endif
}

static void init_tach_devices(void)
{
#if DT_NODE_HAS_STATUS(DT_TACH_INST(0), okay)
	tach_dev[TACH_CH_00] = DEVICE_DT_GET(DT_TACH_INST(0));
#endif
#if DT_NODE_HAS_STATUS(DT_TACH_INST(1), okay)
	tach_dev[TACH_CH_01] = DEVICE_DT_GET(DT_TACH_INST(1));
#endif
#if DT_NODE_HAS_STATUS(DT_TACH_INST(2), okay)
	tach_dev[TACH_CH_02] = DEVICE_DT_GET(DT_TACH_INST(2));
#endif
#if DT_NODE_HAS_STATUS(DT_TACH_INST(3), okay)
	tach_dev[TACH_CH_03] = DEVICE_DT_GET(DT_TACH_INST(3));
#endif
}

int fan_init_n1x(int size, struct fan_dev *fan_tbl)
{	
	//Initialize pwm0, pwm1, tach0, tach1 modules
	init_pwm_devices();
	init_tach_devices();

	if (size > (ARRAY_SIZE(fan_table))) {
		return -ENOTSUP;
	}

	for (int idx = 0; idx < size; idx++) {
		if (!device_is_ready(pwm_dev[fan_tbl[idx].pwm_ch])) {
			LOG_ERR("PWM ch %d not ready", fan_tbl[idx].pwm_ch);
			return -ENODEV;
		}

		if (!device_is_ready(tach_dev[fan_tbl[idx].tach_ch])) {
			LOG_ERR("Tach ch %d not ready", fan_tbl[idx].tach_ch);
			return -ENODEV;
		}

		fan_table[idx].pwm_ch = fan_tbl[idx].pwm_ch;
		fan_table[idx].tach_ch = fan_tbl[idx].tach_ch;
	}

	return 0;
}

int fan_set_duty_cycle_n1x(enum fan_type fan_idx, uint8_t duty_cycle)
{
	int ret = 0;

	if (fan_idx > (ARRAY_SIZE(fan_table))) {
		LOG_ERR("fan_set_duty_cycle_n1x: size > (ARRAY_SIZE(fan_table): %d ", fan_idx);
		return -ENOTSUP;
	}

	struct fan_dev *fan = &fan_table[fan_idx];

	if (fan->pwm_ch >= PWM_DEV_LIST_SIZE) {
		return -EINVAL;
	}

	const struct device *pwm = pwm_dev[fan->pwm_ch];

	if (!device_is_ready(pwm)) {
		LOG_ERR("PWM ch %d not ready", fan->pwm_ch);
		return -ENODEV;
	}

	if (duty_cycle > MAX_DUTY_CYCLE) {
		duty_cycle = MAX_DUTY_CYCLE;
	}

	/*
 	* PWM channel uses main clock frequency i.e. 48 MHz.
 	* For desired frequency of 1 kHz, division should be:
 	*
 	* division = main clock freq / desired freq.
 	*          = 48 MHz / 1000  = 48000.
 	*
 	* PWM Duty cycle = pulse width / period.
	*pwm_period_cycles represents the number of clock cycles that make up one complete period of 
	the PWM signal. 
	This value is determined based on the desired frequency of the PWM signal 
	and the clock frequency driving the PWM hardware.*/
	uint32_t pwm_period_cycles;

	//pwm_reported_cycles_per_sec is the clock frequency driving the PWM hardware
	uint64_t pwm_reported_cycles_per_sec;
	
	ret = pwm_get_cycles_per_sec(pwm, 0, &pwm_reported_cycles_per_sec);
	if (ret) {
		LOG_ERR("PWM : Get cycles API error %d", ret);
		return ret;
	}

	//Test : 20Khz PWM signal -  pwm_cycles_per_sec * Period (48Mhz * (1/28khz))
	//Range - 20khz to 30 khz as per fan spec
	pwm_period_cycles = (uint32_t)(pwm_reported_cycles_per_sec /28000U);

	//Pulse width: On %
	uint32_t pwm_pulse_width_cycles = (uint32_t)((pwm_period_cycles * duty_cycle) / 100U);

	//Polairty inverted due to MOSFET inversion logic near fan connector
	ret = pwm_set_cycles(pwm, 0, pwm_period_cycles, pwm_pulse_width_cycles, PWM_POLARITY_INVERTED);
	if (ret) {
		LOG_ERR("Fan %d pwm setting error: %d", fan_idx ,ret);
		return ret;
	}
	return ret;
}

int fan_read_rpm_n1x(enum fan_type fan_idx, uint16_t *rpm)
{
	int ret;
	struct sensor_value val;
	val.val1 = 0;
	val.val2 = 0;

	if (fan_idx > (ARRAY_SIZE(fan_table))) {
		LOG_ERR("fan_read_rpm_n1x : fan_idx > size of supported fans : %d", fan_idx);
		return -ENOTSUP;
	}

	struct fan_dev *fan = &fan_table[fan_idx];

	if (fan->tach_ch >= TACH_DEV_LIST_SIZE) {
		return -EINVAL;
	}

	const struct device *tach = tach_dev[fan->tach_ch];

	if (!device_is_ready(tach)) {
		LOG_ERR("Tach ch %d not ready", fan->tach_ch);
		return -ENODEV;
	}

	ret = sensor_sample_fetch_chan(tach, SENSOR_CHAN_RPM);
	if (ret) {
		return ret;
	}

	ret = sensor_channel_get(tach, SENSOR_CHAN_RPM, &val);
	if (ret) {
		return ret;
	}

	*rpm = (uint16_t) val.val1;
	return 0;
}

static void fan_disable(enum fan_type fan_idx, enum fan_polarity flag)
{
	int ret = 0;

	if (fan_idx > (ARRAY_SIZE(fan_table))) {
		LOG_ERR("fan_idx > (ARRAY_SIZE(fan_table): %d ", fan_idx);
		return;
	}

	struct fan_dev *fan = &fan_table[fan_idx];

	if (fan->pwm_ch >= PWM_DEV_LIST_SIZE) {
		LOG_ERR("Inval pwm_ch : %d ", fan->pwm_ch);
		return;
	}

	const struct device *pwm = pwm_dev[fan->pwm_ch];
	if (!device_is_ready(pwm)) {
		LOG_DBG("PWM ch %d not ready", fan->pwm_ch);
		return;
	}

	ret = pwm_set_cycles(pwm, 0, 0, 0, (flag == FAN_POLARITY_HIGH ? PWM_POLARITY_INVERTED : PWM_POLARITY_NORMAL));
	if (ret) {
		LOG_ERR("Fan %d disble error: %d", fan_idx ,ret);
		return;
	}
}

void fan_gpio_set_polarity(enum fan_polarity state)
{
	fan_disable(FAN_CPU, state);
	fan_disable(FAN_REAR, state);
}

#if CONFIG_SHELL
static void cmd_fan_info(const struct shell *sh, int argc, const char **argv)
{
	int ret = 0;
	uint64_t pwm_reported_cycles_per_sec;
	uint32_t pwm_period_cycles;
	uint16_t sram0_offset;

	for(uint8_t fan_idx = 0; fan_idx < (sizeof(fan_table)/sizeof(fan_table[0])); fan_idx++) {
		const struct fan_dev *fan = &fan_table[fan_idx];
		const struct device *pwm = pwm_dev[fan->pwm_ch];

		ret = pwm_get_cycles_per_sec(pwm, 0, &pwm_reported_cycles_per_sec);
		if (ret) {
			LOG_ERR("PWM : Get cycles API error %d\n", ret);
			return;
		}

		pwm_period_cycles = (uint32_t)(pwm_reported_cycles_per_sec/28000U);
		sram0_offset = fan_idx? FAN1_PWM: FAN0_PWM;

		shell_fprintf(sh, SHELL_INFO, "FAN_%d:\n"
										"PERIOD = %d\n"
										"PWM = %d\n\n",
										fan_idx,
										pwm_period_cycles,
										appSRAMBAR0_Get(sram0_offset)
									);
	}

	shell_fprintf(sh, SHELL_INFO, "SOC PKG TEMP = %dc\n",
									g_acpi_tbl.prev_soc_temp
									);
}

SHELL_CMD_REGISTER(fan_info, NULL, "print fan information", cmd_fan_info);
#endif