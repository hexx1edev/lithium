export PROJECT_ROOT := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
export BUILD_DIR := $(PROJECT_ROOT)build

export LIBK_DIR := $(PROJECT_ROOT)libk
export LITBOOT_DIR := $(PROJECT_ROOT)litboot
export PROTOCOL_DIR := $(PROJECT_ROOT)protocol
export KERNEL_DIR := $(PROJECT_ROOT)kernel

export KCONFIG_CONFIG := $(PROJECT_ROOT).config
export AUTOCONF_H := $(BUILD_DIR)/include/generated/autoconf.h
export AUTO_CONF := $(BUILD_DIR)/include/config/auto.conf

ifneq ($(wildcard $(KCONFIG_CONFIG)),)
include $(KCONFIG_CONFIG)
export CONFIG_LITBOOT
endif

ARCH_FROM_CONFIG := $(patsubst "%",%,$(CONFIG_ARCH))
export ARCH := $(if $(ARCH_FROM_CONFIG),$(ARCH_FROM_CONFIG),x86_64)

export KCONFIG_CFLAGS := -I$(BUILD_DIR)/include -include $(AUTOCONF_H)

include $(PROJECT_ROOT)scripts/$(ARCH).mk

export CFLAGS := \
    $(ARCH_CFLAGS) \
    -nostdlib \
    -ffreestanding \
    -fno-builtin \
    -fno-jump-tables \
    -I$(LIBK_DIR) \
    -I$(PROTOCOL_DIR) \
    $(KCONFIG_CFLAGS) \
    -O$(CONFIG_OPTIMIZATION_LEVEL)

ifeq ($(CONFIG_DEBUG),y)
	CFLAGS += -g
endif

export LDFLAGS := \
    $(ARCH_LDFLAGS) \
    -nostdlib \
    -fno-builtin