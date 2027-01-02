# Littlebot Firmware
# External dependency management


DEPENDENCY_SCRIPTS_DIR := tools/scripts

TIVAWARE_SETUP_SCRIPT := $(DEPENDENCY_SCRIPTS_DIR)/setup_tivaware.sh

.PHONY: setup-tivaware
.PHONY: check-tivaware
.PHONY: clean-tivaware

# TIVAWARE SDK lifecycle management
# -------------------------------------
# Validate and install the TivaWare SDK.
setup-tivaware:
	@bash "$(TIVAWARE_SETUP_SCRIPT)" --install

# Verify the installed TivaWare SDK.
check-tivaware:
	@bash "$(TIVAWARE_SETUP_SCRIPT)" --check

# Remove the extracted TivaWare SDK.
clean-tivaware:
	@bash "$(TIVAWARE_SETUP_SCRIPT)" --clean


# ARM GNU Toolchain lifecycle management
# -------------------------------------
ARM_SETUP_SCRIPT := $(DEPENDENCY_SCRIPTS_DIR)/setup_toolchain.sh

.PHONY: setup-toolchain
.PHONY: check-toolchain
.PHONY: clean-toolchain
.PHONY: clean-toolchain-cache

# Download, validate and install the toolchain.
setup-toolchain:
	@bash "$(ARM_SETUP_SCRIPT)" --install

# Verify the installed toolchain.
check-toolchain:
	@bash "$(ARM_SETUP_SCRIPT)" --check

# Remove the extracted toolchain.
clean-toolchain:
	@bash "$(ARM_SETUP_SCRIPT)" --clean

# Remove downloaded toolchain archives.
clean-toolchain-cache:
	@bash "$(ARM_SETUP_SCRIPT)" --clean-cache


# lm4flash dependency management
# -------------------------------------
LM4FLASH_SETUP_SCRIPT := $(DEPENDENCY_SCRIPTS_DIR)/setup_lm4flash.sh

.PHONY: setup-lm4flash
.PHONY: check-lm4flash
.PHONY: clean-lm4flash
.PHONY: clean-lm4flash-cache

# Download, validate and install the lm4flash tool.
setup-lm4flash:
	@HOST_CC="$(HOST_CC)" bash "$(LM4FLASH_SETUP_SCRIPT)" --install

# Verify the installed lm4flash tool.
check-lm4flash:
	@bash "$(LM4FLASH_SETUP_SCRIPT)" --check

# Remove the extracted lm4flash tool.
clean-lm4flash:
	@bash "$(LM4FLASH_SETUP_SCRIPT)" --clean

# Remove downloaded lm4flash archives.
clean-lm4flash-cache:
	@bash "$(LM4FLASH_SETUP_SCRIPT)" --clean-cache