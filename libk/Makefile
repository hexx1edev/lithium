LIBK_ELF_BUILD := $(BUILD_DIR)/libk/elf
LIBK_UEFI_BUILD := $(BUILD_DIR)/libk/uefi

SOURCES := $(shell find . -name "*.c")
ELF_OBJECTS := $(patsubst %, $(LIBK_ELF_BUILD)/%.o, $(SOURCES))
UEFI_OBJECTS := $(patsubst %, $(LIBK_UEFI_BUILD)/%.o, $(SOURCES))
DEPS := $(ELF_OBJECTS:.o=.d) $(UEFI_OBJECTS:.o=.d)

TARGETS := $(BUILD_DIR)/libk.a
ifeq ($(CONFIG_LITBOOT),y)
TARGETS += $(BUILD_DIR)/libk-uefi.a
endif

all: $(TARGETS)

-include $(DEPS)

$(BUILD_DIR)/libk.a: $(ELF_OBJECTS)
	@echo "--> Linking $(shell realpath --relative-to="$(PROJECT_ROOT)" "$@")"
	@mkdir -p $(BUILD_DIR)
	@$(AR) rcs $@ $^

$(BUILD_DIR)/libk-uefi.a: $(UEFI_OBJECTS)
	@echo "--> Linking $(shell realpath --relative-to="$(PROJECT_ROOT)" "$@")"
	@mkdir -p $(BUILD_DIR)
	@$(AR) rcs $@ $^

$(LIBK_ELF_BUILD)/%.o: %
	@echo "-> Compiling $< (elf)"
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(LIBK_UEFI_BUILD)/%.o: %
	@echo "-> Compiling $< (uefi)"
	@mkdir -p $(dir $@)
	@$(CC) $(ARCH_UEFI_CFLAGS) -MMD -MP -c $< -o $@
