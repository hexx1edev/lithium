LITBOOT_BUILD := $(BUILD_DIR)/litboot

SOURCES_C := $(shell find . -name "*.c")
SOURCES_ASM := $(shell find . -name "*.S")

OBJECTS_C := $(patsubst %, $(LITBOOT_BUILD)/%.o, $(SOURCES_C))
OBJECTS_ASM := $(patsubst %, $(LITBOOT_BUILD)/%.o, $(SOURCES_ASM))

all: $(BUILD_DIR)/litboot.elf $(BUILD_DIR)/litboot.bin

$(BUILD_DIR)/litboot.elf: $(OBJECTS_C) $(OBJECTS_ASM) $(BUILD_DIR)/libk.a $(BUILD_DIR)/libfdt.a link.ld
	@echo "--> Linking $(shell realpath --relative-to="$(PROJECT_ROOT)" "$@")"
	@mkdir -p $(BUILD_DIR)
	@$(LD) $(LDFLAGS) -T link.ld $(OBJECTS_C) $(OBJECTS_ASM) $(BUILD_DIR)/libk.a $(BUILD_DIR)/libfdt.a -o $@

$(BUILD_DIR)/litboot.bin: $(BUILD_DIR)/litboot.elf
	@echo "--> Generating $(shell realpath --relative-to="$(PROJECT_ROOT)" "$@")"
	@mkdir -p $(BUILD_DIR)
	@$(OBJCOPY) -O binary $< $@

$(LITBOOT_BUILD)/%.o: %
	@mkdir -p $(dir $@)
	@echo "-> Compiling $<"
	@$(CC) $(CFLAGS) -I$(LITBOOT_DIR) -c $< -o $@
