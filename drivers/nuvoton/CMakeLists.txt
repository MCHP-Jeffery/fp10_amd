# Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.

# gpio_ec.h / nuvoton_espi.h in this directory are the shared driver API
# headers referenced by app/ and drivers/espi_hub.h regardless of SoC.
# Always expose this include dir. SoC-specific source files compile only
# when building for NPCX4.
target_include_directories(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    )

if(CONFIG_SOC_SERIES_NPCX4)
target_sources(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/psl.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/psl.h
    )
endif()
