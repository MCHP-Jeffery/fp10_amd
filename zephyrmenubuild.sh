#EC build functions

# Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
#!/bin/bash
COLUMNS=12

function westbuild1723() {
    source ../ecfwwork/zephyr_fork/zephyr-env.sh
    source buildVersion.sh "$1"
    python3 scripts/generate_config.py  $2/boards/microchip/$1/source/EC_CONFIG.xml $2/boards/microchip/$1/source/board_sys_config.h rom/mec1723/ec_sys_config.bin
    west build -c -p auto -b "$1"
    cp build/zephyr/zephyr.bin rom/mec1723
    cd rom/mec1723
    python3 ./mergboot.py
    ./mec175x_spi_gen_linux_x86_64
    python3 filecopy.py
    cp ec.bin $1.bin
    unset board
}


function westbuild1723onboard() {
    source ../ecfwwork/zephyr_fork/zephyr-env.sh
    source buildVersion.sh "$1"
    python3 scripts/generate_config.py  $2/source/EC_CONFIG.xml $2/source/board_sys_config.h rom/mec1723/ec_sys_config.bin
    west build -c -p auto -b "$1"
    cp build/zephyr/zephyr.bin rom/mec1723
    cd rom/mec1723
    python3 ./mergboot.py
    ./mec175x_spi_gen_linux_x86_64
    python3 filecopy.py
    cp ec.bin $2/build/$1.bin
    unset board
}

function westbuild1723onserver() {
    source ../ecfwwork/zephyr_fork/zephyr-env.sh
    python3 scripts/generate_config.py  $2/source/EC_CONFIG.xml $2/source/board_sys_config.h rom/mec1723/ec_sys_config.bin
    west build -c -p auto -b "$1"
    cp build/zephyr/zephyr.bin rom/mec1723
    cd rom/mec1723
    python3 ./mergboot.py
    ./mec175x_spi_gen_linux_x86_64
    python3 filecopy.py
    cp ec.bin $2/build/$1.bin
    unset board
}
function westclean {
  clear
    west build -t clean
}

