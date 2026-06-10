#;*****************************************************************************
#;
#; Copyright (C) 2008-2022 Advanced Micro Devices, Inc. All rights reserved.
#;
#;******************************************************************************

# Open File
f = open("spi_image.bin","rb")
ecrawdata = f.read()
ecrawdata = bytearray(ecrawdata)
f.close()

f = open("ec.bin","wb+")
# EC region of the SPI image: from 0x81000 (FlashEC programs here) up past the
# code/data end (~0xD8B20) and the relocated version stamp (0xF12C0..0xF1400).
# End at 0xF2000 (4KB-aligned) so the whole EC image incl. version is captured.
f.write(ecrawdata[0xB1000:0xF2000])
f.close()