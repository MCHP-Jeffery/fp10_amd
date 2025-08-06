#;*****************************************************************************
#;
#; Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
#;
#;******************************************************************************

#!/bin/bash
if [ ! -d "build" ];then
mkdir build
fi

export current_path=$PWD


cd ../../
####################################copy CMakelist####################################################
cp drivers/microchip/CMakeLists.txt  external_lib/script/build/CMakeLists.txt.microchip
cp external_lib/driver/microchip/CMakeLists.txt drivers/microchip/CMakeLists.txt

cp app/CMakeLists.txt  external_lib/script/build/CMakeLists.txt.app
cp external_lib/app/CMakeLists.txt app/CMakeLists.txt

cp drivers/CMakeLists.txt  external_lib/script/build/CMakeLists.txt.drivers
cp external_lib/driver/CMakeLists.txt drivers/CMakeLists.txt
####################################copy lib from build folder####################################################

cp ./build/app/libapp.a  libamd/lib/libamd.a


####################################remove c code to build####################################################

cp app/usbc/app_4cc.c  external_lib/script/build/app_4cc.c
cp app/usbc/app_ccgx.c external_lib/script/build/app_ccgx.c 

cp drivers/microchip/acpi_mec172x.c  external_lib/script/build/acpi_mec172x.c 
cp drivers/microchip/gpio_mec172x.c   external_lib/script/build/gpio_mec172x.c 
cp drivers/microchip/mchp_espi.c   external_lib/script/build/mchp_espi.c
cp drivers/microchip/mchp_gpio_ctrl.c  external_lib/script/build/mchp_gpio_ctrl.c
cp drivers/microchip/mchp_rtc.c  external_lib/script/build/mchp_rtc.c
cp drivers/microchip/mchp_sleep.c  external_lib/script/build/mchp_sleep.c 
cp drivers/microchip/mchp_uart.c  external_lib/script/build/mchp_uart.c
cp drivers/microchip/mchp_vci.c  external_lib/script/build/mchp_vci.c 
cp drivers/microchip/sram.c  external_lib/script/build/sram.c 

cp drivers/amd_crb_drivers_tps6599x.c  external_lib/script/build/amd_crb_drivers_tps6599x.c 
cp drivers/amd_crb_drivers_tps6699x.c  external_lib/script/build/amd_crb_drivers_tps6699x.c
cp drivers/amd_crb_drivers_ucsi.c  external_lib/script/build/amd_crb_drivers_ucsi.c 
cp drivers/amd_crb_drivers_hpi.c  external_lib/script/build/amd_crb_drivers_hpi.c


cp drivers/dev_mp2845_SVI3.c  external_lib/script/build/dev_mp2845_SVI3.c 
cp drivers/dev_isl9241.c  external_lib/script/build/dev_isl9241.c
cp drivers/dev_mp2945.c  external_lib/script/build/dev_mp2945.c 
cp drivers/amd_crb_drivers_raa489300.c  external_lib/script/build/amd_crb_drivers_raa489300.c


####################################final delete c code ####################################################

rm app/usbc/app_4cc.c  
rm app/usbc/app_ccgx.c 

rm drivers/microchip/acpi_mec172x.c  
rm drivers/microchip/gpio_mec172x.c   
rm drivers/microchip/mchp_espi.c   
rm drivers/microchip/mchp_gpio_ctrl.c  
rm drivers/microchip/mchp_rtc.c  
rm drivers/microchip/mchp_sleep.c  
rm drivers/microchip/mchp_uart.c  
rm drivers/microchip/mchp_vci.c  
rm drivers/microchip/sram.c  

rm drivers/amd_crb_drivers_tps6599x.c  
rm drivers/amd_crb_drivers_tps6699x.c  
rm drivers/amd_crb_drivers_ucsi.c  
rm drivers/amd_crb_drivers_hpi.c  


rm drivers/dev_mp2845_SVI3.c  
rm drivers/dev_isl9241.c  

rm drivers/amd_crb_drivers_raa489300.c  

echo "----------Success!!!-----------"
