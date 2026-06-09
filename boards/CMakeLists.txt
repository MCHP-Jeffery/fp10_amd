# Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.

target_include_directories(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/nuvoton
    ${CMAKE_CURRENT_LIST_DIR}/microchip
    )

if(CONFIG_BOARD_NPCX4MNX_MDSPLUM)
include(${CMAKE_CURRENT_LIST_DIR}/nuvoton/npcx4mnx_mdsplum/source/CMakeLists.txt)
endif()

if(CONFIG_BOARD_NPCX4MNX_MDSPLUM_ECMODULE)
include(${CMAKE_CURRENT_LIST_DIR}/nuvoton/npcx4mnx_mdsplum/source/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/nuvoton/npcx4mnx_mdsplum_ecmodule/source/CMakeLists.txt)
endif()

if(CONFIG_BOARD_NPCX4MNX_MDSDORNE)
include(${CMAKE_CURRENT_LIST_DIR}/nuvoton/npcx4mnx_mdsdorne/source/CMakeLists.txt)
endif()

if(CONFIG_BOARD_NPCX4MNX_MDSAERIS)
include(${CMAKE_CURRENT_LIST_DIR}/nuvoton/npcx4mnx_mdsaeris/source/CMakeLists.txt)
endif()

if(CONFIG_BOARD_MEC1753_MDSPLUM)
include(${CMAKE_CURRENT_LIST_DIR}/microchip/mec1753_mdsplum/source/CMakeLists.txt)
endif()