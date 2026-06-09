#*****************************************************************************
# Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
#******************************************************************************
#*/

PREFIX ?= .
OBJ_DIR ?= $(PREFIX)/obj
LIB_DIR ?= $(PREFIX)/lib


all:
	@mkdir -p $(OBJ_DIR) $(LIB_DIR)
	@if [ ! -s $(LIB_DIR)/libamd.a ] || [ $$(stat -c%s $(LIB_DIR)/libamd.a 2>/dev/null || echo 0) -le 100000 ]; then \
	    if [ -s $(LIB_DIR)/libamd.a.backup ]; then \
	        echo "libamd.a missing or stubbed; restoring from libamd.a.backup"; \
	        cp $(LIB_DIR)/libamd.a.backup $(LIB_DIR)/libamd.a; \
	    else \
	        echo "WARNING: no libamd.a.backup found; falling back to mylib stub build (link will fail)"; \
	        $(CC) -c $(CFLAGS) -MD -Iinclude src/mylib.c -o $(OBJ_DIR)/mylib.o; \
	        $(AR) -rcs $(LIB_DIR)/libamd.a $(OBJ_DIR)/mylib.o; \
	    fi; \
	else \
	    echo "libamd.a already present and non-stub ($$(stat -c%s $(LIB_DIR)/libamd.a) bytes); keeping"; \
	fi

clean:
	rm -rf $(OBJ_DIR)
