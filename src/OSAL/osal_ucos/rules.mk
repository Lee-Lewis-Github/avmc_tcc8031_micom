OSAL_UCOS_DIR := $(GET_LOCAL_DIR)

INCLUDE += -I$(OSAL_UCOS_DIR)

SRC += \
    $(OSAL_UCOS_DIR)/osal_ucos_impl.c

