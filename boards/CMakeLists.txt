# SPDX-License-Identifier: Apache-2.0

if(CONFIG_SOC_FAMILY_MEC)

target_include_directories(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/microchip
    )

endif()

if(CONFIG_BOARD_MEC1723_PHXMAYANLILAC)
include(${CMAKE_CURRENT_LIST_DIR}/microchip/mec1723_phxmayanlilac/source/CMakeLists.txt)
endif()

if(CONFIG_BOARD_MEC1723_STXMAPLE)
include(${CMAKE_CURRENT_LIST_DIR}/microchip/mec1723_stxhmaple/source/CMakeLists.txt)
endif()

if(CONFIG_BOARD_MEC1723_STXBIRMANPLUS)
include(${CMAKE_CURRENT_LIST_DIR}/microchip/mec1723_stxbirmanplus/source/CMakeLists.txt)
endif()