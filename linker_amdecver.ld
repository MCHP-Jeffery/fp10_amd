/**
*Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
*/

MEMORY
    {
    /* AMD Added support EC version check */
    #if CONFIG_SOC_SERIES_MEC172X
    /*
     * Version stamp lives at the top 256 bytes of the 256KB flashed image
     * window (EC 0xB0000..0xF0000; rom/mec1753/filecopy.py copies SPI
     * [0x81000:0xC1000]). Moved up from 0xCFF40 (end of the old 128KB code
     * bank) because enabling eSPI SAF grew .text past 0xD0000 and collided
     * with the stamp. 0xEFF00 sits above the code with large headroom and
     * stays inside the programmed window. Firmware reads the version via the
     * linked symbol, so the absolute address only matters to external tools.
     
         AMDECVER  (rx) : ORIGIN = 0xCFF40,    LENGTH = 256
        AMDECVER  (rx) : ORIGIN = 0xBFF40,    LENGTH = 256 #birmanplus
         AMDECVER  (rx) : ORIGIN = 0xEFF00,    LENGTH = 256 # fp10_ai
     */
    AMDECVER  (rx) : ORIGIN = 0xBFF40,    LENGTH = 256
    #else
    AMDECVER  (rx) : ORIGIN = 0x10070000,    LENGTH = 256
    #endif
    }

#include <zephyr/arch/arm/aarch32/cortex_m/scripts/linker.ld>
