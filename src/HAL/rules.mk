INCLUDE += -I$(TOPDIR)/HAL

SRC 	+= \
	$(TOPDIR)/HAL/HAL_API.c \
	$(TOPDIR)/HAL/HAL_devices.c

include $(TOPDIR)/HAL/HAL_TIMER/rules.mk
include $(TOPDIR)/HAL/HAL_CONSOLE/rules.mk
include $(TOPDIR)/HAL/HAL_ADC_KEY/rules.mk
include $(TOPDIR)/HAL/HAL_GPIO_KEY/rules.mk
include $(TOPDIR)/HAL/HAL_ILL_PWM_OUT/rules.mk
include $(TOPDIR)/HAL/HAL_SPEED_PWM_OUT/rules.mk
include $(TOPDIR)/HAL/HAL_ILL_INPUT_CAPTURE/rules.mk
include $(TOPDIR)/HAL/HAL_SPEED_INPUT_CAPTURE/rules.mk
include $(TOPDIR)/HAL/HAL_CODEC/rules.mk
include $(TOPDIR)/HAL/HAL_POWER_MANAGER/rules.mk
include $(TOPDIR)/HAL/HAL_NVM/rules.mk
include $(TOPDIR)/HAL/HAL_VEHICLE_SIGNAL/rules.mk
include $(TOPDIR)/HAL/HAL_IPC/rules.mk