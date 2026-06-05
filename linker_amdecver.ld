/*
 * Copyright (c) 2013-2014 Wind River Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Linker command/script file
 *
 * Linker script for the Cortex-M platforms.
 */

MEMORY
    {
    /* AMD Added support EC version check */
    #if CONFIG_SOC_SERIES_MEC172X 
    AMDECVER  (rx) : ORIGIN = 0xBFF40,    LENGTH = 256
    #else
    AMDECVER  (rx) : ORIGIN = 0xC0000,    LENGTH = 256
    #endif
    }

#include <arch/arm/aarch32/cortex_m/scripts/linker.ld>
