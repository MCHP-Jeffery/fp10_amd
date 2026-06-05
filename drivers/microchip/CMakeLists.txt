# SPDX-License-Identifier: Apache-2.0

target_sources(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/mchp_rtc.c
    ${CMAKE_CURRENT_LIST_DIR}/mchp_uart.c
    ${CMAKE_CURRENT_LIST_DIR}/mchp_vci.c
    ${CMAKE_CURRENT_LIST_DIR}/mchp_gpio_ctrl.c
    ${CMAKE_CURRENT_LIST_DIR}/sram.c
    ${CMAKE_CURRENT_LIST_DIR}/mchp_uart.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_rtc.h
    ${CMAKE_CURRENT_LIST_DIR}/sram.h
    ${CMAKE_CURRENT_LIST_DIR}/mchp_vci.h 
    ${CMAKE_CURRENT_LIST_DIR}/mchp_gpio_ctrl.h
    ${CMAKE_CURRENT_LIST_DIR}/gpio_ec.h
    ${CMAKE_CURRENT_LIST_DIR}/acpi.h
    ${CMAKE_CURRENT_LIST_DIR}/mchp_uart.h
    )
    
target_sources_ifdef(CONFIG_UDC_MANAGEMENT app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/mchp_espi.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_espi.h
    )

target_sources_ifdef(CONFIG_SLEEP app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/mchp_sleep.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_sleep.h
    )

target_sources_ifdef(CONFIG_SOC_SERIES_MEC172X app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/gpio_mec172x.c
    ${CMAKE_CURRENT_LIST_DIR}/acpi_mec172x.c
    PUBLIC
    )

target_include_directories(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    )
