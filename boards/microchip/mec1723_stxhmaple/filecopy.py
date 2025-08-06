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
f.write(ecrawdata[0xB1000: 0x109000])
f.close()