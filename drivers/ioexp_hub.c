/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "ioexp_hub.h"
void ioexp_por_init(uint32_t pin)
{
		IOEXP_SETBIT(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), IOEXP_IdxOfGroup(pin), 
			IOEXP_IsPushPullPin(pin) ? 1 : 0, 
			IOEXP_IsOpenDrainPin(pin) ? 1 : 0, 
			IOEXP_PORSeting(pin));
}

void ioexp_reset(uint32_t pin)
{
		IOEXP_SETBIT(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), IOEXP_IdxOfGroup(pin), 
			IOEXP_IsPushPullPin(pin) ? 1 : 0, 
			IOEXP_IsOpenDrainPin(pin) ? 1 : 0, 
			IOEXP_PORSeting(pin));
}

uint32_t ioexp_get(uint32_t pin)
{
		return ((0x01ul << IOEXP_IdxOfGroup(pin)) & (IOEXP_SMARTREAD(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), 0x01ul << IOEXP_IdxOfGroup(pin)))) ? 1 : 0;
}

void ioexp_set(uint32_t pin, uint32_t val)
{
		IOEXP_SETOUTPUT(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), 0x01ul << IOEXP_IdxOfGroup(pin), val ? (0x01ul << IOEXP_IdxOfGroup(pin)) : 0);
}

void ioexp_flip(uint32_t pin)
{
		if ((0x01ul << IOEXP_IdxOfGroup(pin)) & (IOEXP_SMARTREAD(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), 0x01ul << IOEXP_IdxOfGroup(pin)))) {
			IOEXP_SETOUTPUT(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), 0x01ul << IOEXP_IdxOfGroup(pin), 0);
		} else {
			IOEXP_SETOUTPUT(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), 0x01ul << IOEXP_IdxOfGroup(pin), 0x01ul << IOEXP_IdxOfGroup(pin));
		}
}

void ioexp_set_type(uint32_t pin, IOEXP_GPIO_TYPE type)
{
		bool isOutput, isOd;

		switch (type) {
			case IOEXP_GPIO_OUTPUT:
				isOutput = true;
				isOd = false;
				break;
			case IOEXP_GPIO_OPEN_DRAIN:
				isOutput = false;
				isOd = true;
				break;
			case IOEXP_GPIO_INPUT:
			default:
				isOutput = isOd = false;
				break;
		}
		IOEXP_SETBIT(IOEXP_I2cSlvAddr(pin), IOEXP_I2cPort(pin), IOEXP_IdxOfGroup(pin), isOutput, isOd, IOEXP_PORSeting(pin));
}


