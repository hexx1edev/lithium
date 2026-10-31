include config.mk

.PHONY: all libk litboot clean

all: litboot

libk:
	@echo "--> Building $@"
	@$(MAKE) -C libk

litboot:
	@echo "--> Building $@"
	@$(MAKE) -C litboot

clean:
	@echo "--> Cleaning up"
	@rm -rf $(BUILD_DIR)
