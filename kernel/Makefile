KERNEL_BUILD := $(BUILD_DIR)/kernel
LIBK := $(BUILD_DIR)/libk.a

SOURCES := $(shell find . -path ./arch -prune -o -name "*.c" -print)
ARCH_SOURCES_C := $(shell find ./arch/$(ARCH) -name "*.c" -print)
ARCH_SOURCES_ASM := $(shell find ./arch/$(ARCH) -name "*.S" -print)

OBJECTS := $(patsubst %, $(KERNEL_BUILD)/%.o, $(SOURCES) $(ARCH_SOURCES_C) $(ARCH_SOURCES_ASM))
DEPS := $(OBJECTS:.o=.d)

CFLAGS += -I$(KERNEL_DIR)

all: $(KERNEL_BUILD)/lithium.elf

-include $(DEPS)

$(KERNEL_BUILD)/lithium.elf: $(OBJECTS) $(LIBK)
	@echo "--> Linking $(shell realpath --relative-to="$(PROJECT_ROOT)" "$@")"
	@mkdir -p $(dir $@)
	@$(LD) $(LDFLAGS) -T link.ld -o $@ $^
ifeq ($(CONFIG_STRIP),y)
	@$(STRIP) $@
endif

$(KERNEL_BUILD)/%.o: %
	@echo "-> Compiling $<"
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@