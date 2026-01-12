OSAL_NONE_DIR := $(GET_LOCAL_DIR)

INCLUDE += -I$(OSAL_NONE_DIR)

SRC += \
    $(OSAL_NONE_DIR)/osal_none_impl.c

