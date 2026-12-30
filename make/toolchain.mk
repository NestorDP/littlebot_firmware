# =============================================================================
# ARM GNU Toolchain configuration
# =============================================================================

TOOLS_DIR ?= .tools

TOOLCHAIN_DIR ?= $(TOOLS_DIR)/toolchains/arm-none-eabi

TOOLCHAIN_BIN_DIR := $(TOOLCHAIN_DIR)/bin

# -----------------------------------------------------------------------------
# Cross-compilation configuration
# -----------------------------------------------------------------------------

CROSS_COMPILE ?= $(TOOLCHAIN_BIN_DIR)/arm-none-eabi-

# -----------------------------------------------------------------------------
# Compiler and binary utilities
# -----------------------------------------------------------------------------

CC      := $(CROSS_COMPILE)gcc
CXX     := $(CROSS_COMPILE)g++
AS      := $(CROSS_COMPILE)as
AR      := $(CROSS_COMPILE)ar
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
SIZE    := $(CROSS_COMPILE)size
NM      := $(CROSS_COMPILE)nm
READELF := $(CROSS_COMPILE)readelf
GDB     := $(CROSS_COMPILE)gdb