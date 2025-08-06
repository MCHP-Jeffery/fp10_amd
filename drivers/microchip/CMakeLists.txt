# SPDX-License-Identifier: Apache-2.0

target_sources(app
    PRIVATE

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
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_espi.h
    )

target_sources_ifdef(CONFIG_SLEEP app
    PRIVATE
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/mchp_sleep.h
    )

target_sources_ifdef(CONFIG_SOC_SERIES_MEC172X app
    PRIVATE
    PUBLIC
    )

target_include_directories(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    )
