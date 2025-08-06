#*****************************************************************************
# Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
#******************************************************************************
#*/

PREFIX ?= .
OBJ_DIR ?= $(PREFIX)/obj
LIB_DIR ?= $(PREFIX)/lib


all:
	mkdir -p $(OBJ_DIR) $(LIB_DIR)
	$(CC) -c $(CFLAGS) -MD -Iinclude src/mylib.c -o $(OBJ_DIR)/mylib.o
	$(AR) -rcs $(LIB_DIR)/libamd.a $(OBJ_DIR)/mylib.o

clean:
	rm -rf $(OBJ_DIR) $(LIB_DIR)