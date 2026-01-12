# set the default toolchain to arm eabi and set a #define
TOOLCHAIN_DIR ?= /opt/gcc-linaro-7.2.1-2017.11-x86_64_arm-eabi
TOOLCHAIN_PREFIX ?= $(TOOLCHAIN_DIR)/bin/arm-eabi-
#TOOLCHAIN_PREFIX ?= /opt/armv7/codesourcery/bin/arm-none-linux-gnueabi-

LIBGCC := $(shell $(TOOLCHAIN_PREFIX)gcc $(CFLAGS) -print-libgcc-file-name)

LIBCDIR 	:= $(TOOLCHAIN_DIR)/arm-eabi/libc/usr/lib
LIBGCCDIR 	:= $(TOOLCHAIN_DIR)/lib/gcc/arm-eabi/7.2.1
LIBGCC := -lm -L$(LIBCDIR) -L$(LIBGCCDIR) -lc -lgcc

AS := $(TOOLCHAIN_PREFIX)as
CC := $(TOOLCHAIN_PREFIX)gcc
LD := $(TOOLCHAIN_PREFIX)ld
SIZE := $(TOOLCHAIN_PREFIX)size
OBJCOPY := $(TOOLCHAIN_PREFIX)objcopy
OBJDUMP := $(TOOLCHAIN_PREFIX)objdump

INCLUDE += -I$(OUTDIR) -Iinclude
INCLUDE += -I$(LIBCDIR)/../include -I$(LIBGCCDIR)/include 


