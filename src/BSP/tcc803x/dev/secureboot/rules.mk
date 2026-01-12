LOCAL_DIR := $(GET_LOCAL_DIR)

INCLUDE += \
	-I$(LOCAL_DIR)/include \

LIBS += \
	$(LOCAL_DIR)/lib/libsecureboot.a
