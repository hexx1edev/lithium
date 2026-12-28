LITBOOT_BUILD := $(BUILD_DIR)/litboot
LIBK_UEFI := $(BUILD_DIR)/libk-uefi.a

SOURCES := $(shell find . -path ./edk2 -prune -o -name "*.c" -print)
OBJECTS := $(patsubst %, $(LITBOOT_BUILD)/%.o, $(SOURCES))
DEPS := $(OBJECTS:.o=.d)

LITBOOT_LLD := lld-link

ARCH_UEFI_CFLAGS += -I$(LITBOOT_DIR)

all: $(LITBOOT_BUILD)/BOOTX64.EFI

-include $(DEPS)

$(LITBOOT_BUILD)/BOOTX64.EFI: $(OBJECTS) $(LIBK_UEFI)
	@echo "--> Linking $(shell realpath --relative-to="$(PROJECT_ROOT)" "$@")"
	@mkdir -p $(dir $@)
	@$(LITBOOT_LLD) $(ARCH_UEFI_LDFLAGS) /out:$@ $^
ifeq ($(CONFIG_STRIP),y)
	@$(STRIP) $@
endif

$(LITBOOT_BUILD)/%.o: %
	@echo "-> Compiling $<"
	@mkdir -p $(dir $@)
	@$(CC) $(ARCH_UEFI_CFLAGS) -MMD -MP -c $< -o $@
