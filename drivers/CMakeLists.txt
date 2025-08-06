#EC drivers build options

# Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.

if (CONFIG_PS2_KEYBOARD OR CONFIG_PS2_MOUSE)
target_sources(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/ps2kbaux.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/ps2kbaux.h
    )
endif()

target_sources_ifdef(CONFIG_KSCAN_EC app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/kbs_matrix.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/kbs_matrix.h
    ${CMAKE_CURRENT_LIST_DIR}/kbs_keymap.h
    )

if (CONFIG_KSCAN_EC OR CONFIG_PS2_KEYBOARD)
    if (CONFIG_EC_AMDCRB_KEYBOARD)
        target_sources(app
        PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/amdcrb_keymap.c
    )
    endif()
endif()

if (CONFIG_USBC_DRIVERS)
    if (CONFIG_USBC_TIPD_TPS6599X)
        target_sources(app
        PRIVATE
        PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_tps6599x.h
    )
    endif()
endif()

if (CONFIG_USBC_DRIVERS)
    if (CONFIG_USBC_TIPD_TPS6699X)
        target_sources(app
        PRIVATE
        PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_tps6699x.h
        ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_raa489300.h
    )
    endif()
endif()

target_sources_ifdef(CONFIG_USBC_DRIVERS app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_pd.c
    ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_spiFlash.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_hpi.h
    ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_pd.h
    ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_spiFlash.h
    ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_ucsi.h
    ${CMAKE_CURRENT_LIST_DIR}/amd_crb_drivers_ucsi_internal.h
    )

target_sources_ifdef(CONFIG_IO_EXPANDER app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/dev_pca9535.c
    ${CMAKE_CURRENT_LIST_DIR}/ioexp_hub.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/dev_pca9535.h
    ${CMAKE_CURRENT_LIST_DIR}/ioexp_hub.h
    )

target_sources_ifdef(CONFIG_THERMAL_MANAGEMENT app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/adc_sensors.c
    ${CMAKE_CURRENT_LIST_DIR}/peci_hub.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/adc_sensors.h
    ${CMAKE_CURRENT_LIST_DIR}/peci_hub.h
    )

target_sources(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/acpiplanes.c
    ${CMAKE_CURRENT_LIST_DIR}/eeprom.c
    ${CMAKE_CURRENT_LIST_DIR}/i2c_hub.c
    ${CMAKE_CURRENT_LIST_DIR}/espi_hub.c
    ${CMAKE_CURRENT_LIST_DIR}/espioob_mngr.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/acpiplanes.h
    ${CMAKE_CURRENT_LIST_DIR}/eeprom.h
    ${CMAKE_CURRENT_LIST_DIR}/i2c_hub.h
    ${CMAKE_CURRENT_LIST_DIR}/espi_hub.h
    ${CMAKE_CURRENT_LIST_DIR}/espioob_mngr.h
    ${CMAKE_CURRENT_LIST_DIR}/fan.h
    ${CMAKE_CURRENT_LIST_DIR}/led.h
    ${CMAKE_CURRENT_LIST_DIR}/fwSt.h
    )

target_sources_ifdef(CONFIG_SOC_FAMILY_MEC app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/led.c
    PUBLIC
    )

target_sources_ifdef(CONFIG_VR_CONFIG_TABLE app
    PRIVATE
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/dev_mp2845_SVI3.h
    )
target_sources_ifdef(CONFIG_BATTERY_MANAGEMENT app
   PRIVATE
   ${CMAKE_CURRENT_LIST_DIR}/dev_smtbty.c
   PUBLIC
   ${CMAKE_CURRENT_LIST_DIR}/dev_smtbty.h
   ${CMAKE_CURRENT_LIST_DIR}/dev_isl9241.h
   )

target_sources(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/dev_ina219.c
    ${CMAKE_CURRENT_LIST_DIR}/dev_mpc.c
    ${CMAKE_CURRENT_LIST_DIR}/dev_sbtsi.c
    # ${CMAKE_CURRENT_LIST_DIR}/dev_pca9557.c
    ${CMAKE_CURRENT_LIST_DIR}/dev_pca9535.c
    ${CMAKE_CURRENT_LIST_DIR}/dev_max695x.c
    ${CMAKE_CURRENT_LIST_DIR}/postcode_led_hub.c
    ${CMAKE_CURRENT_LIST_DIR}/dev_lm95234.c
    ${CMAKE_CURRENT_LIST_DIR}/dev_tmp432.c 
    ${CMAKE_CURRENT_LIST_DIR}/dev_utility.c
    ${CMAKE_CURRENT_LIST_DIR}/dev_cpld.c
    ${CMAKE_CURRENT_LIST_DIR}/fwSt.c
    PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/dev_ina219.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_mpc.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_sbtsi.h
    # ${CMAKE_CURRENT_LIST_DIR}/dev_pca9557.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_pca9535.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_max695x.h
    ${CMAKE_CURRENT_LIST_DIR}/postcode_led_hub.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_lm95234.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_tmp432.h
    # ${CMAKE_CURRENT_LIST_DIR}/dev_mp2945.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_utility.h
    ${CMAKE_CURRENT_LIST_DIR}/dev_cpld.h
    )
    


target_include_directories(app
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    )
