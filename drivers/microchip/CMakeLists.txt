# SPDX-License-Identifier: Apache-2.0
#
# Microchip MEC17x-specific drivers ONLY. Common drivers (i2c_hub, eeprom,
# espi_hub, espioob_mngr, kbs_matrix, ps2kbaux, adc_sensors, ...) live in the
# top-level drivers/ and are compiled there - do NOT duplicate them here.

# ---------------------------------------------------------------------------
# AMD MEC low-level driver layer (mchp_*). App/board code includes mchp_uart.h,
# mchp_gpio_ctrl.h, sram.h, mchp_vci.h, ...
# ---------------------------------------------------------------------------
target_sources(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/mchp_uart.c
    ${CMAKE_CURRENT_LIST_DIR}/mchp_gpio_ctrl.c
    # mchp_vci.c TEMP-DISABLED: SoC HAL mismatch (MCHP_GPIO undeclared); vci unused
    # ${CMAKE_CURRENT_LIST_DIR}/mchp_vci.c
    ${CMAKE_CURRENT_LIST_DIR}/sram.c
    # mchp_rtc.c  TEMP-DISABLED: needs SoC HAL port (struct rtc_regs / MCHP_RTC_CTRL_*)
    # ${CMAKE_CURRENT_LIST_DIR}/mchp_rtc.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_uart.h
    ${CMAKE_CURRENT_LIST_DIR}/mchp_gpio_ctrl.h
    ${CMAKE_CURRENT_LIST_DIR}/mchp_vci.h
    ${CMAKE_CURRENT_LIST_DIR}/sram.h
    ${CMAKE_CURRENT_LIST_DIR}/mchp_rtc.h
    ${CMAKE_CURRENT_LIST_DIR}/gpio_ec.h
    )

target_sources_ifdef(CONFIG_UDC_MANAGEMENT app
    PRIVATE
    # mchp_espi.c TEMP-DISABLED: needs SoC HAL port (struct mbox_regs)
    # ${CMAKE_CURRENT_LIST_DIR}/mchp_espi.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_espi.h
    )

target_sources_ifdef(CONFIG_SLEEP app
    PRIVATE
    # mchp_sleep.c TEMP-DISABLED: needs ECIA group-src API port
    # ${CMAKE_CURRENT_LIST_DIR}/mchp_sleep.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_sleep.h
    )

# ---------------------------------------------------------------------------
# Keyboard keymaps (MCHP-specific variants)
# ---------------------------------------------------------------------------
if (CONFIG_KSCAN_EC OR CONFIG_PS2_KEYBOARD)
    if (CONFIG_EC_GTECH_KEYBOARD)
        target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/gtech_keymap.c)
    endif()
    if (CONFIG_EC_FUJITSU_KEYBOARD)
        target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fujitsu_keymap.c)
    endif()
endif()

# ---------------------------------------------------------------------------
# Post-code display / thermal (peripheral)
# ---------------------------------------------------------------------------
target_sources_ifdef(CONFIG_POSTCODE_MANAGEMENT app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/port80display.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/port80display.h
    )

target_sources_ifdef(CONFIG_THERMAL_MANAGEMENT app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/peci_hub.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/peci_hub.h
    )

# ---------------------------------------------------------------------------
# led + vci common headers
# ---------------------------------------------------------------------------
target_sources(app
    PRIVATE
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/led.h
    ${CMAKE_CURRENT_LIST_DIR}/vci.h
    )

target_sources_ifdef(CONFIG_SOC_FAMILY_MEC app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/led.c
    # eSPI ACPI shared-memory buffer (gs_eSpiMmioSpace). On Nuvoton this comes
    # from libamd.a; the clean MCHP lib does not carry it, so define it here.
    ${CMAKE_CURRENT_LIST_DIR}/mchp_acpi_shm.c
    PUBLIC
    )

# ---------------------------------------------------------------------------
# MEC172X SoC-specific drivers (this board is MEC1753 -> MEC172X series)
# ---------------------------------------------------------------------------
target_sources_ifdef(CONFIG_SOC_SERIES_MEC172X app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/gpio_mec172x.c
    # fan_mec172x.c  TEMP-DISABLED: needs MCHP fan.h with enum fan_polarity; fan unused
    # ${CMAKE_CURRENT_LIST_DIR}/fan_mec172x.c
    # vci_mec172x.c  TEMP-DISABLED: missing board.h (upstream header)
    # acpi_mec172x.c TEMP-DISABLED: missing postcodemgmt.h (upstream header)
    # ${CMAKE_CURRENT_LIST_DIR}/vci_mec172x.c
    # ${CMAKE_CURRENT_LIST_DIR}/acpi_mec172x.c
    PUBLIC
    )

target_include_directories(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    )
