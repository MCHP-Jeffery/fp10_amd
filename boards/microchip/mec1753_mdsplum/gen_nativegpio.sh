#!/bin/bash
# Microchip MEC1753 native GPIO auto-generator.
# Uses the Microchip variant of nativeGPIO_AutoGen.pl (emits common_mec172x.h style pins
# and MCHP_GPIO_CTRL_PWRG_* enumerators).
perl ../../../scripts/nativeGPIO_AutoGen_Microchip.pl -outdir ./source/gpioAutoGen/ -maincsv=./Plum_main.csv -program=Plum
