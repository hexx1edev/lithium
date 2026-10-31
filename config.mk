export ARCH := x86_64

export PROJECT_ROOT := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

include $(PROJECT_ROOT)scripts/$(ARCH).mk

export BUILD_DIR := $(PROJECT_ROOT)build

export LIBK_DIR := $(PROJECT_ROOT)libk
export LITBOOT_DIR := $(PROJECT_ROOT)litboot
export PROTOCOL_DIR := $(PROJECT_ROOT)protocol

export CFLAGS := \
    $(ARCH_CFLAGS) \
    -nostdlib \
    -ffreestanding \
    -fno-builtin \
    -fno-jump-tables \
    -I$(LIBK_DIR) \
    -I$(PROTOCOL_DIR) \
    -I. \
    -Wall -Wextra       # better to use these flags sometimes

export LDFLAGS := \
    $(ARCH_LDFLAGS) \
    -nostdlib \
    -fno-builtin
