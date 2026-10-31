LITBOOT_BUILD := $(BUILD_DIR)/litboot

SOURCES := $(shell find . -path ./edk2 -prune -o -name "*.c" -print)
OBJECTS := $(patsubst %, $(LITBOOT_BUILD)/%.o, $(SOURCES))

LITBOOT_CC := clang
LITBOOT_LLD := lld-link

ifeq ($(ARCH),x86_64)
LITBOOT_CFLAGS := \
    --target=x86_64-pc-windows-msvc \
    -std=c11 \
    -ffreestanding \
    -fshort-wchar \
    -mno-red-zone \
    -fno-stack-protector \
    -Wall -Wextra \
    -Iedk2 \
    -Iedk2/X64 \
    -I.

LITBOOT_LDFLAGS := \
    /machine:x64 \
    /subsystem:efi_application \
    /entry:efi_main \
    /nodefaultlib
else
$(error Unsupported UEFI architecture: $(ARCH))
endif

all: $(LITBOOT_BUILD)/BOOTX64.EFI

$(LITBOOT_BUILD)/BOOTX64.EFI: $(OBJECTS)
	@echo "--> Linking $(shell realpath --relative-to="$(PROJECT_ROOT)" "$@")"
	@mkdir -p $(dir $@)
	@$(LITBOOT_LLD) $(LITBOOT_LDFLAGS) /out:$@ $^

$(LITBOOT_BUILD)/%.o: %
	@echo "-> Compiling $<"
	@mkdir -p $(dir $@)
	@$(LITBOOT_CC) $(LITBOOT_CFLAGS) -c $< -o $@
