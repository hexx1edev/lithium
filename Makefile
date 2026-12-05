include config.mk

.PHONY: all libk litboot kernel clean distclean mrproper
.PHONY: menuconfig guiconfig defconfig blankconfig oldconfig olddefconfig alldefconfig allnoconfig allyesconfig savedefconfig

all: $(AUTOCONF_H) libk $(if $(filter y,$(CONFIG_LITBOOT)),litboot) $(if $(filter y,$(CONFIG_KERNEL)),kernel)

libk: $(AUTOCONF_H)
	@echo "--> Building $@"
	@$(MAKE) -C libk

litboot: $(AUTOCONF_H) libk
	@echo "--> Building $@"
	@$(MAKE) -C litboot

kernel: $(AUTOCONF_H) libk
	@echo "--> Building $@"
	@$(MAKE) -C kernel

$(AUTOCONF_H): $(KCONFIG_CONFIG)
	@mkdir -p $(dir $(AUTOCONF_H)) $(dir $(AUTO_CONF))
	@genconfig --header-path $(AUTOCONF_H) --config-out $(AUTO_CONF) Kconfig

no-dot-config-targets := clean distclean mrproper menuconfig guiconfig defconfig blankconfig %_defconfig oldconfig olddefconfig alldefconfig allnoconfig allyesconfig savedefconfig

ifeq ($(filter $(no-dot-config-targets),$(MAKECMDGOALS)),)
$(KCONFIG_CONFIG):
	@echo "Error: $(notdir $@) not found." >&2
	@exit 1
endif

export MENUCONFIG_STYLE ?= aquatic

menuconfig:
	@menuconfig Kconfig
	@if [ -f $(KCONFIG_CONFIG) ]; then $(MAKE) --no-print-directory $(AUTOCONF_H); fi

guiconfig:
	@guiconfig Kconfig
	@if [ -f $(KCONFIG_CONFIG) ]; then $(MAKE) --no-print-directory $(AUTOCONF_H); fi

defconfig:
	@if [ -f configs/$(ARCH)_defconfig ]; then \
		defconfig --kconfig Kconfig configs/$(ARCH)_defconfig; \
	else \
		alldefconfig Kconfig; \
	fi
	@$(MAKE) --no-print-directory $(AUTOCONF_H)

%_defconfig:
	@defconfig --kconfig Kconfig configs/$@
	@$(MAKE) --no-print-directory $(AUTOCONF_H)

oldconfig:
	@oldconfig Kconfig
	@$(MAKE) --no-print-directory $(AUTOCONF_H)

olddefconfig:
	@olddefconfig Kconfig
	@$(MAKE) --no-print-directory $(AUTOCONF_H)

alldefconfig:
	@alldefconfig Kconfig
	@$(MAKE) --no-print-directory $(AUTOCONF_H)

allnoconfig blankconfig:
	@allnoconfig Kconfig
	@$(MAKE) --no-print-directory $(AUTOCONF_H)

allyesconfig:
	@allyesconfig Kconfig
	@$(MAKE) --no-print-directory $(AUTOCONF_H)

savedefconfig:
	@savedefconfig --out defconfig Kconfig

clean:
	@echo "--> Cleaning up"
	@rm -rf $(BUILD_DIR)

distclean mrproper: clean
	@rm -f $(KCONFIG_CONFIG) $(KCONFIG_CONFIG).old defconfig
