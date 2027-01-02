# Littlebot Hardware Operations
# -------------------------------------

# Hardware tool configuration
LM4FLASH ?= $(TOOLS_DIR)/lm4tools/bin/lm4flash
LM4FLASH_FLAGS ?=

# Firmware artifacts
FLASH_IMAGE ?= build/release/image.bin

# Hardware identification
ICDI_USB_ID ?= 1cbe:00fd
LSUSB ?= lsusb

# Phony targets
.PHONY: flash
.PHONY: flash-only
.PHONY: check-hardware
.PHONY: hardware-info

# Firmware programming
flash: all
	@$(MAKE) --no-print-directory flash-only

flash-only: check-lm4flash
	@test -f "$(FLASH_IMAGE)" || { \
		echo "[ERROR] Firmware binary not found: $(FLASH_IMAGE)"; \
		exit 1; \
	}
	@echo "[INFO] Programming Littlebot firmware"
	@echo "[INFO] Image: $(FLASH_IMAGE)"
	@"$(LM4FLASH)" $(LM4FLASH_FLAGS) "$(FLASH_IMAGE)"
	@echo "[OK] Firmware programming completed"

# Hardware detection
check-hardware:
	@command -v "$(LSUSB)" >/dev/null 2>&1 || { \
		echo "[ERROR] lsusb is not installed"; \
		exit 1; \
	}
	@echo "[INFO] Detecting LaunchPad ICDI interface"
	@"$(LSUSB)" -d "$(ICDI_USB_ID)" || { \
		echo "[ERROR] LaunchPad ICDI interface not detected"; \
		exit 1; \
	}
	@echo "[OK] LaunchPad ICDI interface detected"

# Hardware configuration information
hardware-info:
	@echo "Littlebot hardware configuration"
	@echo "--------------------------------"
	@echo "Programmer:       $(LM4FLASH)"
	@echo "Programmer flags: $(LM4FLASH_FLAGS)"
	@echo "Firmware image:   $(FLASH_IMAGE)"
	@echo "ICDI USB ID:      $(ICDI_USB_ID)"
