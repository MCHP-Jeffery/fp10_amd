#;*****************************************************************************
#; * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
#; ******************************************************************************
#; */


#!/bin/bash
if [ ! -d "build" ];then
mkdir build
fi

export current_path=$PWD
cp ./spi_cfg.txt  ../../../rom/mec1723/spi_cfg.txt
cp ./filecopy.py  ../../../rom/mec1723/filecopy.py
cd ../../../
. ./zephyrmenubuild.sh
export board=mec1723_stxbirmanplus
if [ T"$1" == T"server" ];then
echo "This is server build"
cd ./boards/microchip/$board/
. ./gen_ioexptable.sh
. ./gen_nativegpio.sh
cd ../../..
westbuild1723onserver $board $current_path
elif [ T"$1" == T"" ];then
echo "This is local build, if you want to build on server please use build server"
cd ./boards/microchip/$board/
. ./gen_ioexptable.sh
. ./gen_nativegpio.sh
cd ../../..
westbuild1723onboard $board $current_path
else
echo "error please use right arg, if you want to build on server please use build server"
fi