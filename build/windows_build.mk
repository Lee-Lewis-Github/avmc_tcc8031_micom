####################################################
####     Tools Path Definition       ####
####################################################
ifeq ($(TOOLDIR), )
TOOLDIR 	= C:/SysGCC/arm-eabi
TARGET		= arm-eabi
LIBGCCDIR 	= $(TOOLDIR)/lib/gcc/$(TARGET)/7.2.0
endif

LIBCDIR 	= $(TOOLDIR)/$(TARGET)/lib
LIBGCC		=  -lm -L$(LIBCDIR) -L$(LIBGCCDIR) -lc -lgcc
AS		= $(TOOLDIR)/bin/$(TARGET)-as
CC		= $(TOOLDIR)/bin/$(TARGET)-gcc
LD 		= $(TOOLDIR)/bin/$(TARGET)-ld
SIZE		= $(TOOLDIR)/bin/$(TARGET)-size
OBJCOPY	 	= $(TOOLDIR)/bin/$(TARGET)-objcopy
OBJDUMP 	= $(TOOLDIR)/bin/$(TARGET)-objdump

####################################################
#####      File Definition           ####
####################################################
INCLUDE		+= -I$(LIBGCCDIR)/include -I$(TOOLDIR)/$(TARGET)/include
