/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "f_fanImplt.h"
#include "gpio_ec.h"

static uintptr_t rpm2pwm_0_regsbase = DT_REG_ADDR(DT_NODELABEL(rpmfan0));
static uintptr_t rpm2pwm_1_regsbase = DT_REG_ADDR(DT_NODELABEL(rpmfan1));

#define PWM_BASE(x)             (DT_REG_ADDR(DT_NODELABEL(pwm0)) + (x<<4))      // x=0,1,2,..,11
#define TACH_BASE(x)            (DT_REG_ADDR(DT_NODELABEL(tach0)) + (x<<4))     // x=0,1,2

LOG_MODULE_REGISTER(fanimplt, CONFIG_FANCTRL_LOG_LEVEL);

static uint16_t _tachCountToRpmConversion_rpm(uint8_t ch, uint16_t cnt)
{
	uint16_t minRPM = 0;
	uint8_t multiplier = 0;
	uint8_t tachEdge = 0;
	uint8_t poles = 0;
	uint16_t rpm = 0;
	struct rpm2pwm_regs *regs = (struct rpm2pwm_regs *)(ch == 0 ? rpm2pwm_0_regsbase : rpm2pwm_1_regsbase);

	uint16_t config = regs->FNCFG;

	switch(((config >> FAN_CONFIGURATION_RANGE_REG_POS) & FAN_CONFIGURATION_RANGE_REG_MASK))
	{
		case FAN_CONFIGURATION_RANGE_MINIMUM_RPM_500_TACH_COUNT_MULTIPLIER_1:
		{
			multiplier = 1;
			minRPM = 500;
		}
		break;

		case FAN_CONFIGURATION_RANGE_MINIMUM_RPM_1000_TACH_COUNT_MULTIPLIER_2:
		{
			multiplier = 2;
			minRPM = 1000;
		}
		break;

		case FAN_CONFIGURATION_RANGE_MINIMUM_RPM_2000_TACH_COUNT_MULTIPLIER_4:
		{
			multiplier = 4;
			minRPM = 2000;
		}
		break;

		case FAN_CONFIGURATION_RANGE_MINIMUM_RPM_4000_TACH_COUNT_MULTIPLIER_8:
		{
			multiplier = 8;
			minRPM = 4000;
		}
		break;
		default:
			break;
	}

	switch(((config >> FAN_CONFIGURATION_EDGES_REG_POS) & FAN_CONFIGURATION_EDGES_REG_MASK))
	{
		case FAN_CONFIGURATION_EDGES_TACH_EDGES_3_FAN_POLES_1:
		{
			tachEdge = 3;
			poles = 1;
		}
		break;

		case FAN_CONFIGURATION_EDGES_TACH_EDGES_5_FAN_POLES_2:
		{
			tachEdge = 5;
			poles = 2;
		}
		break;

		case FAN_CONFIGURATION_EDGES_TACH_EDGES_7_FAN_POLES_3:
		{
			tachEdge = 7;
			poles = 3;
		}
		break;

		case FAN_CONFIGURATION_EDGES_TACH_EDGES_9_FAN_POLES_4:
		{
			tachEdge = 9;
			poles = 4;
		}
		break;
		default:
			break;
	}

	rpm = (uint32_t)(multiplier * ((tachEdge - 1) * 60 * FAN_RPMPWM_FAN_CLK_DEFAULT)  / (cnt * poles));

	return (rpm >= minRPM ? rpm : 0);

}

uint8_t RPinit(uint8_t pwmCh, uint8_t tachCh)
{
	struct rpm2pwm_regs *regs = (struct rpm2pwm_regs *)(pwmCh == 0 ? rpm2pwm_0_regsbase : rpm2pwm_1_regsbase);

	if (pwmCh == 0)
	{
		gpio_configure_pin(EC_GPIO_053, MD_GPIO_MUX_FUN2); // GPWM0
	}
	else if (pwmCh == 1)
	{
		gpio_configure_pin(EC_GPIO_054, MD_GPIO_MUX_FUN2); // GPWM1
	}
	else
	{
		return 1;
	}

	if (tachCh == 0)
	{
		gpio_configure_pin(FANTACH0_EC, MD_GPIO_MUX_FUN2); // GTACH0
	}
	else if (tachCh == 1)
	{
		gpio_configure_pin(EC_GPIO_051, MD_GPIO_MUX_FUN2); // GTACH1
	}
	else
	{
		return 1;
	}

	regs->FNSET = (uint16_t)FAN_SETTING_INITIALIZATION;
	regs->FNCFG = (uint16_t)FAN_CONFIGURATION_MANUAL_MODE_INITIALIZATION;
	regs->FNSPNUPCFG = (uint8_t)FAN_SPIN_UP_CONFIGURATION_INITIALIZATION;
	regs->FNSTP = (uint8_t)FAN_STEP_INITIALIZATION;
	regs->TACHCNT = (uint8_t)FAN_VALID_TACH_COUNT_INITIALIZATION;

	return 0;
}

uint8_t RPSpeedDrive_cnt(uint8_t ch, uint16_t val)
{
	struct rpm2pwm_regs *regs = (struct rpm2pwm_regs *)(ch == 0 ? rpm2pwm_0_regsbase : rpm2pwm_1_regsbase);

	if ((val & (~FAN_SETTING_REG_MASK)) > 0)
	{
		return 1;
	}
	regs->FNSET = (uint16_t)((val & FAN_SETTING_REG_MASK) << FAN_SETTING_REG_POS);

	return 0;
}

uint16_t RPSpeedGet_rpm(uint8_t ch)
{
	struct rpm2pwm_regs *regs = (struct rpm2pwm_regs *)(ch == 0 ? rpm2pwm_0_regsbase : rpm2pwm_1_regsbase);

	uint16_t tachCount = (uint16_t)((regs->TACHREAD >> FAN_TACH_READING_REG_POS) & FAN_TACH_READING_REG_MASK);

	return _tachCountToRpmConversion_rpm(ch, tachCount);
}

void fanPwmFreqSetWithOption(uint8_t pwmCh, uint32_t pwmFreq, bool activeHigh, uint8_t dutyCycle)
{
	uint32_t tempConfig = 0;
	uint32_t clockSource = 0;
	uint32_t preDivider = 0;
	uint32_t tempTime = 0;
	uint32_t onTime = 0;
	uint32_t offTime = 0;
	struct pwm_regs *regs = (struct pwm_regs *)PWM_BASE(pwmCh);

	/* Select 100KHz clock source if the PWM frequency is less than 1KHz else 48 MHz.*/
	clockSource = ((pwmFreq <= FAN_PWM_INTERNAL_CLK_LEVEL) ? FAN_PWMX_CONFIGURATION_CLOCK_SELECT_LOW : FAN_PWMX_CONFIGURATION_CLOCK_SELECT_HIGH);
	tempConfig |= ((clockSource & FAN_PWMX_CONFIGURATION_CLOCK_SELECT_REG_MASK) << FAN_PWMX_CONFIGURATION_CLOCK_SELECT_REG_POS);

	activeHigh = ((activeHigh > 0) ? FAN_PWMX_CONFIGURATION_INVERT_ACTIVE_HIGH : FAN_PWMX_CONFIGURATION_INVERT_ACTIVE_LOW);
	tempConfig |= ((activeHigh & FAN_PWMX_CONFIGURATION_INVERT_REG_MASK) << FAN_PWMX_CONFIGURATION_INVERT_REG_POS);


	/* Minimum PWM_Frequency should be 1 */
	if(pwmFreq == 0 )
	{
		pwmFreq = 1;
	}

	/* Select the clock divider, so that user can vary 100% duty cycle */
	if(clockSource)
	{
		preDivider = (uint16_t)(((uint32_t)(FAN_PWM_INTERNAL_LOW_CLK)/(pwmFreq * FAN_PWM_DUTYCYCLE_PERCENTAGE_100)) - 1);
	}
  	else
	{
		preDivider = (uint16_t)(((uint32_t)(FAN_PWM_INTERNAL_HIGH_CLK)/(pwmFreq * FAN_PWM_DUTYCYCLE_PERCENTAGE_100)) - 1);
	}

	/* Ensure the pre_divider doesnt cross the count more than 4 bits */
	if (preDivider > 15)
	{
		preDivider = 15;
	}

	tempConfig |= (uint32_t)((preDivider & FAN_PWMX_CONFIGURATION_CLOCK_PRE_DIVIDER_REG_MASK) << FAN_PWMX_CONFIGURATION_CLOCK_PRE_DIVIDER_REG_POS);

  	if(clockSource)
	{
		tempTime = (uint32_t)(FAN_PWM_INTERNAL_LOW_CLK/((preDivider + 1)*pwmFreq));
	}
  	else
	{
		tempTime = (uint32_t)(FAN_PWM_INTERNAL_HIGH_CLK/((preDivider + 1)*pwmFreq));
	}

  	onTime = (uint32_t)((uint32_t)(tempTime * dutyCycle)/FAN_PWM_DUTYCYCLE_PERCENTAGE_100);
	offTime = (uint32_t)((uint32_t)(tempTime * (FAN_PWM_DUTYCYCLE_PERCENTAGE_100 - dutyCycle))/FAN_PWM_DUTYCYCLE_PERCENTAGE_100);
	if (onTime == 0)
	{
		tempConfig |= ((FAN_PWMX_CONFIGURATION_PWM_ENABLE_DISABLED & FAN_PWMX_CONFIGURATION_PWM_ENABLE_REG_MASK) << FAN_PWMX_CONFIGURATION_PWM_ENABLE_REG_POS);
	}
	else
	{
		tempConfig |= ((FAN_PWMX_CONFIGURATION_PWM_ENABLE_ENABLED & FAN_PWMX_CONFIGURATION_PWM_ENABLE_REG_MASK) << FAN_PWMX_CONFIGURATION_PWM_ENABLE_REG_POS);
	}

	regs->CONFIG = tempConfig;
	regs->COUNT_ON = (uint32_t)((onTime & FAN_PWMX_COUNTER_ON_TIME_REG_MASK) << FAN_PWMX_COUNTER_ON_TIME_REG_POS);
	regs->COUNT_OFF = (uint32_t)((offTime & FAN_PWMX_COUNTER_OFF_TIME_REG_MASK) << FAN_PWMX_COUNTER_OFF_TIME_REG_POS);
}

uint8_t fanPwmSpeedSet(uint8_t ch, uint16_t speed)
{
	fanPwmFreqSetWithOption(ch, FAN_PWMX_CLOCK_INPUTS_VALUE, true, speed);
	return 0;
}

uint8_t fanPwminit(uint8_t pwmCh, uint8_t tachCh)
{
	struct pwm_regs *regs = (struct pwm_regs *)PWM_BASE(pwmCh);

	if ((s_pwmPinControl[pwmCh] == 0) || (pwmCh >= ePWM_CHNUMBER_MAX))
	{
		return 1;
	}

	gpio_configure_pin(s_pwmPinControl[pwmCh], (MD_GPIO_MUX_FUN1 | MD_GPIO_INTERRUPT_DISABLED | MD_GPIO_PAD_NONE));

	regs->CONFIG = (uint32_t)FAN_PWMX_CONFIGURATION_INITIALIZATION;
	regs->COUNT_ON = (uint32_t)FAN_PWMX_COUNTER_ON_TIME_INITIALIZATION;
	regs->COUNT_OFF = (uint32_t)FAN_PWMX_COUNTER_OFF_TIME_INITIALIZATION;

	fanPwmFreqSetWithOption(pwmCh, FAN_PWMX_CLOCK_INPUTS_VALUE, true, 0x0);
	return 0;
}

uint8_t fanPwmTachinit(uint8_t pwmCh, uint8_t tachCh)
{
	struct pwm_regs *regs_p = (struct pwm_regs *)PWM_BASE(pwmCh);
	struct tach_regs *regs_t = (struct tach_regs *)TACH_BASE(tachCh);

	if ((s_pwmPinControl[pwmCh] == 0) || (pwmCh >= ePWM_CHNUMBER_MAX))
	{
		return 1;
	}

	//gpio_configure_pin(s_pwmPinControl[pwmCh], (MD_GPIO_MUX_FUN1 | MD_GPIO_INTERRUPT_DISABLED | MD_GPIO_PAD_NONE));
	*(volatile uint32_t *)GPIO_Pin2Addr(s_pwmPinControl[pwmCh]) |= (MD_GPIO_MUX_FUN1 | MD_GPIO_INTERRUPT_DISABLED | MD_GPIO_PAD_NONE);

	regs_p->CONFIG = (uint32_t)FAN_PWMX_CONFIGURATION_INITIALIZATION;
	regs_p->COUNT_ON = (uint32_t)FAN_PWMX_COUNTER_ON_TIME_INITIALIZATION;
	regs_p->COUNT_OFF = (uint32_t)FAN_PWMX_COUNTER_OFF_TIME_INITIALIZATION;

	fanPwmFreqSetWithOption(pwmCh, FAN_PWMX_CLOCK_INPUTS_VALUE, true, 0x0);

	if (tachCh < eTACH_CHNUMBER_MAX)
	{
		//gpio_configure_pin(s_tachPinControl[tachCh], (MD_GPIO_MUX_FUN1 | MD_GPIO_DIRECTION_INPUT | MD_GPIO_INTERRUPT_EITHER_EDGE));
		*(volatile uint32_t *)GPIO_Pin2Addr(s_tachPinControl[tachCh]) |= (MD_GPIO_MUX_FUN1 | MD_GPIO_DIRECTION_INPUT | MD_GPIO_INTERRUPT_EITHER_EDGE);

		regs_t->CONTROL = (uint32_t)FAN_TACHX_CONTROL_FAN_MODE_INITIALIZATION;
	}
	return 0;

}

uint16_t fanPwmTachGet_rpm(uint8_t tachCh)
{
	struct tach_regs *regs = (struct tach_regs *)TACH_BASE(tachCh);

	if (tachCh >= eTACH_CHNUMBER_MAX)
	{
		return 0;
	}

	if (((regs->STATUS >> FAN_TACHX_STATUS_TACH_COUNT_READY_STATUS_REG_POS) & FAN_TACHX_STATUS_TACH_COUNT_READY_STATUS_REG_MASK) == FAN_TACHX_STATUS_TACH_COUNT_READY_STATUS_READING_READY)
	{
		uint16_t tachCnt = (uint32_t)((regs->CONTROL >> FAN_TACHX_CONTROL_TACHX_COUNTER_REG_POS) & FAN_TACHX_CONTROL_TACHX_COUNTER_REG_MASK);

		if ((tachCnt == FAN_TACHX_CONTROL_TACHX_COUNTER_REG_MASK) || (tachCnt == 0))
		{
			return 0;
		}
		else
		{
			return ((FAN_TACHX_RPM_CYCLE * FAN_TACHX_INTERNAL_CLK_DEFAULT) / tachCnt);
		}
	}
	else
	{
		LOG_INF("Fan tach %d does not ready", tachCh);

		return 0;
	}
}

