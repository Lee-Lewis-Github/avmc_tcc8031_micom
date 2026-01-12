
INCLUDE += -I$(TOPDIR)/SERVICE
SRC += \
	$(TOPDIR)/SERVICE/suspend.c \

include $(TOPDIR)/SERVICE/console/rules.mk
include $(TOPDIR)/SERVICE/NVMManager/rules.mk
include $(TOPDIR)/SERVICE/IPC/rules.mk
include $(TOPDIR)/SERVICE/HSMManager/rules.mk

