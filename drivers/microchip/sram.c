/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#include "sram.h"

//#define ESPI_MM_CFG_BASE  (0x400F3800)
static uintptr_t espi_iom_regsbase = DT_REG_ADDR(DT_NODELABEL(espi0));

void md_sram_init(MD_SRAM_INSTANCE ins, MD_SRAM_ACC_TYPE accType, uint32_t size, uint32_t hostAddrHigh, uint32_t hostAddrLow, void * ecAddr)
{
	struct espi_iom_regs *regs = (struct espi_iom_regs *)espi_iom_regsbase;

	union {
		uint16_t u16Cfg;
		struct {
			uint16_t En      : 1;
			uint16_t accType : 2;
			uint16_t         : 1;
			uint16_t ramSize : 4; // 0 - 1B; 1 - 2B; 3 - 4B; ... 8 - 256B; ... 15 - 32KB
		} f;
	} cfgWord = {0};

	assert (NULL != ecAddr);
	assert (0 == ((uint32_t)ecAddr & 0xFF));
	if (NULL == ecAddr || ((uint32_t)ecAddr & 0xFF)) return;

	assert (size != 0 && size <= 0x8000);
	if (size == 0 || size > 0x8000) return;

	uint16_t ramSize = 0;
	//for ( ; !(size & 0x01); size >>= 1, ramSize++ );
	for(ramSize =0;!(size & 0x01);  ramSize++ )
	{
		size >>= 1;
	}
	assert (size == 1);
	if (size != 1) return;

	cfgWord.f.ramSize = ramSize;
	if (accType != MD_SRAM_ACC_DISABLE) {
		cfgWord.f.En = 1;
		cfgWord.f.accType = accType;
	}

	regs->SRAMBAR[ins].EC_SRAM_BASE_MSH = (uint16_t)(((uint32_t)ecAddr >> 16) & 0xFFFF);
	regs->SRAMBAR[ins].EC_SRAM_BASE_LSH = (uint16_t)((uint32_t)ecAddr & 0xFFFF);
	regs->SRAMBAR[ins].VACCSZ = cfgWord.u16Cfg;

	regs->HSRAMBAR[ins].HBASE_MSH = (uint16_t)(((uint32_t)hostAddrLow >> 16) & 0xFFFF);
	regs->HSRAMBAR[ins].HBASE_LSH = (uint16_t)((uint32_t)hostAddrLow & 0xFFFF);
	regs->HSRAMBAR[ins].ACCSZ = cfgWord.u16Cfg;
}
