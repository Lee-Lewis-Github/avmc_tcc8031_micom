
INCLUDE += -I$(TOPDIR)/APP
include $(TOPDIR)/APP/ConsoleDemoApp/rules.mk
include $(TOPDIR)/APP/VehicleSignalDemoApp/rules.mk
include $(TOPDIR)/APP/KeyApp/rules.mk
include $(TOPDIR)/APP/NVMManagerApp/rules.mk
include $(TOPDIR)/APP/PowerManagerApp/rules.mk
include $(TOPDIR)/APP/SystemMonitoringApp/rules.mk
include $(TOPDIR)/APP/SdmSampleApp/rules.mk

SRC += \
	$(TOPDIR)/APP/main.c 

