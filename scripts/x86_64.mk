export ARCH_CFLAGS := \
    --target=x86_64-unknown-elf \
    -march=x86-64 \
    -mcmodel=kernel \
    -mno-red-zone \
    -mgeneral-regs-only \
    -fno-pic \
    -fno-pie \
    -fno-stack-protector

export ARCH_LDFLAGS := \
    --target=x86_64-unknown-elf \
    -fuse-ld=lld \
    -march=x86-64 \
    -mcmodel=kernel \
    -Wl,-no-pie

export ARCH_UEFI_CFLAGS := \
    --target=x86_64-pc-windows-msvc \
    -std=c11 \
    -ffreestanding \
    -fshort-wchar \
    -mno-red-zone \
    -fno-stack-protector \
    -Wall -Wextra \
    -Iedk2 \
    -Iedk2/X64 \
    -I. \
    -I$(LIBK_DIR) \
    -I$(PROTOCOL_DIR) \
    $(KCONFIG_CFLAGS)

ifeq ($(CONFIG_DEBUG),y)
	ARCH_UEFI_CFLAGS += -g
endif

export ARCH_UEFI_LDFLAGS := \
    /machine:x64 \
    /subsystem:efi_application \
    /entry:efi_main \
    /nodefaultlib

export CC := clang
export LD := clang
export AR := llvm-ar
export OBJCOPY := llvm-objcopy
export STRIP := llvm-strip