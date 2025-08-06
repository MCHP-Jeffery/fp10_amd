#EC target build options

# Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.


#!/bin/bash
. ./zephyrmenubuild.sh

PS3="Select which CRB EC you want to build or delete build:"
select option in \
"MEC1723 PHX Mayan/Lilac" \
"MEC1723 STXH Maple" \
"MEC1723 STX BirmanPlus" \
"Delete Build" \
"Exit"
do
    case $option in
    "Exit")
        break;;
    "MEC1723 PHX Mayan/Lilac")
        export board=mec1723_phxmayanlilac
        break;;
    "MEC1723 STXH Maple")
        export board=mec1723_stxhmaple
        break;;
    "MEC1723 STX BirmanPlus")
        export board=mec1723_stxbirmanplus
        break;;
    "Delete Build")
        westclean
        break;;
    *)
        clear
        echo "Wrong Selection";;
esac
done

if [ T"$board" != T"" ];then
cd ./boards/microchip/$board/
. ./gen_ioexptable.sh
. ./gen_nativegpio.sh
cd ../../..
cp ./boards/microchip/$board/spi_cfg.txt ./rom/mec1723/spi_cfg.txt
cp ./boards/microchip/$board/filecopy.py ./rom/mec1723/filecopy.py
westbuild1723 $board $PWD
fi

