/*****************************************************************************
 *
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 *
 ******************************************************************************
 */

/*
 * eSPI ACPI shared-memory buffer for the Microchip (MEC) build.
 *
 * On Nuvoton this 256-byte region is provided by the prebuilt AMD library
 * (libamd.a) and wired into the NPCX eSPI peripheral SHM driver. The clean
 * Microchip library (libamd_mchp_v2.a) does not carry it, and no source file
 * in the tree defines it, so the symbol is undefined at link time for the
 * MEC1753 build.
 *
 * App code references it as a fixed 256-byte array (see drivers/espi_hub.c:54
 * `extern uint8_t gs_eSpiMmioSpace[256];`). The other externs size it with
 * CONFIG_ESPI_NPCX_PERIPHERAL_ACPI_SHD_MEM_SIZE, which is an NPCX-only Kconfig
 * (undefined on MEC, so those become incomplete-array externs). 256 bytes is
 * therefore the correct definition size on both.
 *
 * Layout/semantics mirror the Nuvoton definition: 256-byte aligned and
 * initialised to 0xFF (ACPI "no data" convention). The actual hardware wiring
 * of this buffer into the Microchip XEC eSPI ACPI SHM window
 * (CONFIG_ESPI_PERIPHERAL_ACPI_SHM_REGION_PORT_NUM) is brought up together
 * with drivers/microchip/mchp_espi.c; until then this serves as the EC-side
 * ACPI scratch region the app reads/writes.
 *
 * Guarded by CONFIG_SOC_FAMILY_MEC so the Nuvoton build (which gets the symbol
 * from libamd.a) never sees a duplicate definition.
 */

#ifdef CONFIG_SOC_FAMILY_MEC

#include <stdint.h>

__attribute__((aligned(256)))
uint8_t gs_eSpiMmioSpace[256] = { [0 ... 255] = 0xFF };

#endif /* CONFIG_SOC_FAMILY_MEC */
