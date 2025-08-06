/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */


#include "u_numbers.h"

TtempFix u_num_temp_flt2fix(TtempFlt flt)
{
	TtempFix fix = {0x001F};
	uint32_t u32Tmp;
	int32_t  i32Tmp;

	if (flt < -U_NUM_TEMPERATURE_FIX_POINT_ENCODING_OFFSET)
		return fix;

	if (flt > (255.875 - U_NUM_TEMPERATURE_FIX_POINT_ENCODING_OFFSET)) {
		fix.u16 = 0xFFFF;
		return fix;
	}

	i32Tmp = flt * 1000;
	i32Tmp += (U_NUM_TEMPERATURE_FIX_POINT_ENCODING_OFFSET * 1000);
	u32Tmp = i32Tmp % 1000;

	fix.f.integer = (i32Tmp / 1000);
	fix.f.decimal = u32Tmp / 125;
	fix.f.reserved_4_0 = 0;

	return fix;
}

TtempFlt u_num_temp_fix2flt(TtempFix fix)
{
	TtempFlt flt = 0.0;

	flt = ((int32_t)fix.f.integer - U_NUM_TEMPERATURE_FIX_POINT_ENCODING_OFFSET);
	flt += (((TtempFlt)(fix.f.decimal * 125)) / 1000.0f);

	return flt;
}

TtempF16 u_num_temp_fltTof16(TtempFlt flt)
{
	TtempF16 f16;
	if (flt >= 127.99609375f) {
		f16.u16 = 0x7FFF;
		return f16;
	}

	if (flt <= -128.0f) {
		f16.u16 = 0x8000;
		return f16;
	}

	f16.u16 = (uint16_t)((int16_t)(flt / (1.0 / 256)));
	return f16;
}

TtempFlt u_num_temp_f16Toflt(TtempF16 f16)
{
	return (TtempFlt)((1.0 / 256) * (int16_t)f16.u16);
}


