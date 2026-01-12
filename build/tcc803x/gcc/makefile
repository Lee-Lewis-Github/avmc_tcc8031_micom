####################################################
#
# NAME: Makefile - Telechips TCC803x MCU SDK Makefile
# Brief history
# -------------
# Created by : Sangwon, Lee	2016/08/19
#
####################################################

#TARGET_HOST	= linux
TARGET_HOST	?= windows

#
# Basically our sdk is based on ucos. But...in case of release without ucos source code, use "make TARGET_RTOS=none" command
#
#TARGET_RTOS	?= ucos
TARGET_RTOS	?= freertos
#TARGET_RTOS	?= none

BOOT_SNOR ?= yes
#
# Select chipset
#
TARGET_CHIPSET	?= tcc803x
#TARGET_CHIPSET	?= tcc803xpe

#
#Add TCC803x SoC's Division
#
#TARGET_SOC_REV	?=
TARGET_SOC_REV	?=cs

# Find the local dir of the make file
GET_LOCAL_DIR	= $(patsubst %/,%,$(dir $(word $(words $(MAKEFILE_LIST)),$(MAKEFILE_LIST))))
MKDIR		= mkdir -p

TOPDIR 		= ./../../../src
INCLUDE		= -I.
OUTDIR   	= ./output
PROJECT		= boot
CURDIR		= ./

# TCC803x VFP soupport only 16 mode, not support 32 mode
#OS_CPU_VFP = d16
OS_CPU_VFP = none

# include target host envitionments.
include ./../../$(TARGET_HOST)_build.mk

ASMSRC		=
SRC		=

OBJS		= $(SRC:.c=.o) $(ASMSRC:.S=.o)
LIBS =

####################################################
####             Option Definition              ####
####################################################

CFLAGS	= $(INCLUDE) $(PRE_DEFINES) -gdwarf-2 -W -Wall -Werror -Wstrict-prototypes -Wno-trigraphs -O0
CFLAGS	+= -fno-strict-aliasing -fno-common -pipe
CFLAGS	+= -marm -mcpu=cortex-r5 -fno-builtin -finline
CFLAGS  += -g -Wno-unused-parameter -Wno-unused-function
#CFLAGS	+= -marm -march=armv7-r -fno-builtin -finline
#CFLAGS += -mfloat-abi=softfp -mfpu=neon -ftree-vectorize -ftree-vectorizer-verbose=6
#CFLAGS	+= -mvectorize-with-neon-quad

CFLAGS += -fno-gcse

ifeq ($(OS_CPU_VFP),d16)
CFLAGS += -mfpu=vfpv3-d16 -mfloat-abi=softfp -DVFP_D16 -DNEON_USE
else ifeq ($(OS_CPU_VFP),none)
CFLAGS += -mfloat-abi=soft
endif

# Add Single Run prebuilt constant
ifeq ($(TARGET_SOC_REV),cs)
CFLAGS += -DTCC803x_CS
endif

ifeq ($(TARGET_RTOS),ucos)
CFLAGS += -DOSAL_INCLUDE -DOS_UCOS
else ifeq ($(TARGET_RTOS),freertos)
CFLAGS += -DOSAL_INCLUDE -DOS_FREERTOS
else
CFLAGS += -DOSAL_INCLUDE -DOS_NONE
endif

ifeq ($(TARGET_CHIPSET),tcc803xpe)
CFLAGS += -DTCC803xPE
endif
ifeq ($(BOOT_SNOR), yes)
CFLAGS += -DSNOR_STANDALONE
endif

CFLAGS += -nostdinc

ifeq ($(BOOT_SNOR), yes)
ifeq ($(TARGET_SOC_REV),)
LDFLAGS = --cref -Bstatic -nostdlib -nostartfiles -p -EL -T linker.ld -Map $(OUTDIR)/$(PROJECT).map
else ifeq ($(TARGET_SOC_REV),cs)
LDFLAGS = --cref -Bstatic -nostdlib -nostartfiles -p -EL -T linker_cs.ld -Map $(OUTDIR)/$(PROJECT).map
endif
else
LDFLAGS	= --cref -Bstatic -nostdlib -nostartfiles -p -EL -T linker_onRAM.ld -Map $(OUTDIR)/$(PROJECT).map
endif

OCFLAGS = -O binary -R .note -R .comment -S

# SDK function configuration include
include $(CURDIR)/config.mk

# compile modules include
include $(TOPDIR)/rules.mk


all: $(OUTDIR)/$(PROJECT).bin

ifeq ($(TARGET_CHIPSET), tcc803xpe)
$(OUTDIR)/$(PROJECT).bin : $(OBJS)
	$(MKDIR) $(OUTDIR)
	$(LD) $(LDFLAGS) -o $(OUTDIR)/$(PROJECT) $(OBJS) $(LIBGCC) $(LIBS)
	$(OBJCOPY) $(OCFLAGS) $(OUTDIR)/$(PROJECT) $@
	@echo ---------------------------------------------------------------
	$(SIZE) $(OUTDIR)/$(PROJECT)
	@echo ---------------------------------------------------------------
	@echo  Finished ...
else
$(OUTDIR)/$(PROJECT).bin : $(OBJS)
	$(MKDIR) $(OUTDIR)
	$(LD) $(LDFLAGS) -o $(OUTDIR)/$(PROJECT) $(OBJS) $(LIBGCC) $(LIBS)
	$(OBJCOPY) $(OCFLAGS) $(OUTDIR)/$(PROJECT) $@
	@echo ---------------------------------------------------------------
	$(SIZE) $(OUTDIR)/$(PROJECT)
	chmod 777 mkrom_$(TARGET_HOST)_$(TARGET_SOC_REV).sh
	./mkrom_$(TARGET_HOST)_$(TARGET_SOC_REV).sh
	@echo ---------------------------------------------------------------
	@echo  Finished ...
endif

NOECHO ?= @

%.o : %.S
	@echo compile: $<
	$(NOECHO) $(CC) -c $(CFLAGS) -o $@ $<

%.o : %.c
	@echo compile: $<
	$(NOECHO) $(CC) -c $(CFLAGS) -o $@ $<

clean:
	rm -f $(OBJS)
	rm -f $(OUTDIR)/$(PROJECT)
	rm -f $(OUTDIR)/$(PROJECT).map
	rm -f $(OUTDIR)/$(PROJECT).bin

 dep:
	$(CC) -M $(INCLUDE) $(SRCS) > .depend

ifeq (.depend,$(wildcard .depend))
include .depend
endif
