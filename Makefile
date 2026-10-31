include config.mk

.PHONY: all libk libfdt litboot clean

all: litboot

libk:
	@echo "--> Building $@"
	@$(MAKE) -C libk

libfdt:
	@echo "--> Building $@"
	@$(MAKE) -C libfdt

litboot: libk libfdt
	@echo "--> Building $@"
	@$(MAKE) -C litboot

clean:
	@echo "--> Cleaning up"
	@rm -rf $(BUILD_DIR)