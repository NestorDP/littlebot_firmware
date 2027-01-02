# Copyright (c) 2022-2026 Nestor D. Pereira Neto

# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:

# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.

# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

.DEFAULT_GOAL := all

# External dependencies
# ---------------------
THIRD_PARTY_DIR ?= third_party
TOOLS_DIR       := .tools
SDK_DIR         := $(TOOLS_DIR)/sdk

FREERTOS_DIR ?= $(THIRD_PARTY_DIR)/FreeRTOS
NANOPB_DIR   ?= $(THIRD_PARTY_DIR)/nanopb

TIVAWARE_DIR ?= $(SDK_DIR)/tivaware

# Include the nanopb provided Makefile rules
include $(NANOPB_DIR)/extra/nanopb.mk
include make/dependencies.mk
include make/toolchain.mk
include make/hardware.mk

# Toolchain
# ---------------------
# TOOLCHAIN ?= arm-none-eabi-
# CC        := $(TOOLCHAIN)gcc
# CXX       := $(TOOLCHAIN)g++
# AS        := $(TOOLCHAIN)as
# LD        := $(TOOLCHAIN)ld
# OBJCOPY   := $(TOOLCHAIN)objcopy
# AR        := $(TOOLCHAIN)ar
# SIZE      := $(TOOLCHAIN)size

# Defer compiler-dependent queries until required.
# Dependency management targets must work without an installed toolchain.
ARM_SYSROOT = $(shell $(CC) -print-sysroot)

# Development tools
CLANG_FORMAT ?= clang-format
CLANG_TIDY   ?= clang-tidy
BEAR         ?= bear

# Coverage tools
GCOV  ?= gcov
GCOVR ?= gcovr

# Documentation configuration
# -----------------------------
DOXYGEN        ?= doxygen
SPHINX_BUILD   ?= sphinx-build
SPHINX_FLAGS   ?=
BROWSER        ?= xdg-open

DOCS_DIR       := docs
DOXYGEN_CONFIG := $(DOCS_DIR)/Doxyfile
DOXYGEN_HTML   := $(DOCS_DIR)/html
DOXYGEN_XML    := $(DOCS_DIR)/xml

SPHINX_SOURCE  := $(DOCS_DIR)
SPHINX_OUTPUT  := $(DOCS_DIR)/_build
SPHINX_HTML    := $(SPHINX_OUTPUT)/html

# Host unit testing toolchain
# -----------------------------
HOST_CC ?= gcc

TEST_SANITIZE ?= 1

UNITY_DIR := tests/third_party/unity
UNITY_SRC_DIR := $(UNITY_DIR)/src

HOST_CPPFLAGS := -Iinclude
HOST_CPPFLAGS += -Itests/unit/mocks
HOST_CPPFLAGS += -Itests/unit/fixtures
HOST_CPPFLAGS += -Itests/unit/mocks/tivaware

HOST_CPPFLAGS += -isystem $(TIVAWARE_DIR)
HOST_CPPFLAGS += -isystem $(UNITY_SRC_DIR)

HOST_CPPFLAGS += -DUNITY_SUPPORT_64
HOST_CPPFLAGS += -DPART_TM4C123GH6PM

HOST_CFLAGS := -std=c11
HOST_CFLAGS += -Wall
HOST_CFLAGS += -Wextra
HOST_CFLAGS += -Wpedantic
HOST_CFLAGS += -Wconversion
HOST_CFLAGS += -Wsign-conversion
HOST_CFLAGS += -Wshadow
HOST_CFLAGS += -Wstrict-prototypes
HOST_CFLAGS += -Wmissing-prototypes
HOST_CFLAGS += -Werror
HOST_CFLAGS += -g3
HOST_CFLAGS += -O0
HOST_CFLAGS += -UNDEBUG
HOST_CFLAGS += -fno-sanitize-recover=all

HOST_DEPFLAGS := -MD
HOST_DEPFLAGS += -MP

HOST_LDFLAGS :=
HOST_LDLIBS := -lm

ifeq ($(TEST_SANITIZE),1)
HOST_CFLAGS  += -fsanitize=address,undefined
HOST_CFLAGS  += -fno-omit-frame-pointer

HOST_LDFLAGS += -fsanitize=address,undefined
endif

# Third-party unit testing framework flags
# -----------------------------
UNITY_CFLAGS := -std=c11
UNITY_CFLAGS += -Wall
UNITY_CFLAGS += -Wextra
UNITY_CFLAGS += -g3
UNITY_CFLAGS += -O0

ifeq ($(TEST_SANITIZE),1)
UNITY_CFLAGS += -fsanitize=address,undefined
UNITY_CFLAGS += -fno-omit-frame-pointer
UNITY_CFLAGS += -fno-sanitize-recover=all
endif

# Coverage configuration
# -----------------------------
TEST_COVERAGE ?= 0

COVERAGE_COMPONENT ?= all

COVERAGE_ROOT_DIR := build/coverage
COVERAGE_BUILD_DIR := $(COVERAGE_ROOT_DIR)/$(COVERAGE_COMPONENT)
COVERAGE_REPORT_DIR := $(COVERAGE_BUILD_DIR)/reports

ifneq ($(filter $(COVERAGE_COMPONENT),motor encoder motor-driver),)
COVERAGE_LINE_MIN ?= 85
COVERAGE_BRANCH_MIN ?= 85
else
COVERAGE_LINE_MIN ?= 80
COVERAGE_BRANCH_MIN ?= 80
endif

# Supported coverage components
COVERAGE_COMPONENTS := all serial pwm motor encoder motor-driver

ifeq ($(filter $(COVERAGE_COMPONENT),$(COVERAGE_COMPONENTS)),)
    $(error Unsupported COVERAGE_COMPONENT: $(COVERAGE_COMPONENT))
endif

# Coverage compilation flags
# -----------------------------
ifeq ($(TEST_COVERAGE),1)
HOST_CFLAGS += --coverage
HOST_CFLAGS += -fprofile-abs-path

HOST_LDFLAGS += --coverage

UNITY_CFLAGS += --coverage
UNITY_CFLAGS += -fprofile-abs-path
endif

# Coverage source filters
# -----------------------------
COVERAGE_SERIAL_FILTER := \
    '^src/littlebot_hal/interface/serial_port\.c$$'

COVERAGE_PWM_FILTER := \
    '^src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware\.c$$'

COVERAGE_MOTOR_FILTER := \
    '^src/littlebot_hal/hardware_driver/motor_tm4c123_tivaware\.c$$'

COVERAGE_ENCODER_FILTER := \
    '^src/littlebot_hal/hardware_driver/encoder_tm4c123_tivaware\.c$$'

COVERAGE_MOTOR_DRIVER_FILTER := \
    '^src/littlebot_hal/interface/motor_driver\.c$$'

# Common coverage flags
COVERAGE_FLAGS := --root .
COVERAGE_FLAGS += --gcov-executable $(GCOV)

# Component-specific coverage filters
ifeq ($(COVERAGE_COMPONENT),serial)
COVERAGE_FLAGS += --filter $(COVERAGE_SERIAL_FILTER)
else ifeq ($(COVERAGE_COMPONENT),pwm)
COVERAGE_FLAGS += --filter $(COVERAGE_PWM_FILTER)
else ifeq ($(COVERAGE_COMPONENT),motor)
COVERAGE_FLAGS += --filter $(COVERAGE_MOTOR_FILTER)
else ifeq ($(COVERAGE_COMPONENT),encoder)
COVERAGE_FLAGS += --filter $(COVERAGE_ENCODER_FILTER)
else ifeq ($(COVERAGE_COMPONENT),motor-driver)
COVERAGE_FLAGS += --filter $(COVERAGE_MOTOR_DRIVER_FILTER)
else ifeq ($(COVERAGE_COMPONENT),all)
COVERAGE_FLAGS += --filter $(COVERAGE_SERIAL_FILTER)
COVERAGE_FLAGS += --filter $(COVERAGE_PWM_FILTER)
COVERAGE_FLAGS += --filter $(COVERAGE_MOTOR_FILTER)
COVERAGE_FLAGS += --filter $(COVERAGE_ENCODER_FILTER)
COVERAGE_FLAGS += --filter $(COVERAGE_MOTOR_DRIVER_FILTER)
endif

# Project configuration
# ---------------------
TARGET := image

BUILD_TYPE ?= release
STRICT     ?= 0

SRC_DIR   := src
INC_DIR   := include
BUILD_DIR := build/$(BUILD_TYPE)

LINKER_SCRIPT := tm4c123gh6pm.lds

ELF_IMAGE := $(BUILD_DIR)/$(TARGET).elf
BIN_IMAGE := $(BUILD_DIR)/$(TARGET).bin
MAP_FILE  := $(BUILD_DIR)/$(TARGET).map

# External library directories
# -----------------------------
FREERTOS_SOURCE_DIR	:= $(FREERTOS_DIR)/Source
FREERTOS_PORT_DIR 	:= $(FREERTOS_SOURCE_DIR)/portable/GCC/ARM_CM4F
FREERTOS_MEM_DIR  	:= $(FREERTOS_SOURCE_DIR)/portable/MemMang
FREERTOS_HEAP 			?= heap_2

DRIVERLIB_UTILS_DIR := $(TIVAWARE_DIR)/utils

# Architecture configuration
# -----------------------------
CPUFLAGS := -mcpu=cortex-m4
CPUFLAGS += -mthumb
CPUFLAGS += -mlittle-endian

FPUFLAGS := -mfpu=fpv4-sp-d16
FPUFLAGS += -mfloat-abi=hard

ARCHFLAGS := $(CPUFLAGS) $(FPUFLAGS)

# Preprocessor configuration
# -----------------------------
CPPFLAGS := -DPART_TM4C123GH6PM

CPPFLAGS += -I$(INC_DIR)
CPPFLAGS += -I$(SRC_DIR)
CPPFLAGS += -I.

CPPFLAGS += -isystem $(FREERTOS_SOURCE_DIR)/include
CPPFLAGS += -isystem $(FREERTOS_PORT_DIR)
CPPFLAGS += -isystem $(TIVAWARE_DIR)
CPPFLAGS += -isystem $(NANOPB_DIR)

# Language and compilation configuration
# -----------------------------
CFLAGS := $(ARCHFLAGS)
CFLAGS += -std=c11
CFLAGS += -ffunction-sections
CFLAGS += -fdata-sections

DEPFLAGS := -MD -MP

# Build configurations
# -----------------------------
ifeq ($(BUILD_TYPE),debug)
    CFLAGS   += -Og -g3
    CPPFLAGS += -DDEBUG

else ifeq ($(BUILD_TYPE),release)
    CFLAGS += -O2

else
    $(error Unsupported BUILD_TYPE: $(BUILD_TYPE))

endif

# Compiler diagnostics
# -----------------------------
WFLAGS := -Wall -Wextra -Wpedantic

# Type safety
WFLAGS += -Wconversion
WFLAGS += -Wsign-conversion
WFLAGS += -Wdouble-promotion
WFLAGS += -Wfloat-conversion
WFLAGS += -Wfloat-equal
WFLAGS += -Wcast-qual
WFLAGS += -Wcast-align=strict

# Functions
WFLAGS += -Wstrict-prototypes
WFLAGS += -Wmissing-prototypes
WFLAGS += -Wmissing-declarations
WFLAGS += -Wold-style-definition

# Control flow
WFLAGS += -Wduplicated-cond
WFLAGS += -Wduplicated-branches
WFLAGS += -Wlogical-op
WFLAGS += -Wjump-misses-init
WFLAGS += -Wswitch-default
WFLAGS += -Wswitch-enum
WFLAGS += -Wimplicit-fallthrough=5

# Memory safety
WFLAGS += -Wnull-dereference
WFLAGS += -Warray-bounds=2
WFLAGS += -Wpointer-arith
WFLAGS += -Wvla

# Declarations
WFLAGS += -Wshadow
WFLAGS += -Wundef
WFLAGS += -Wredundant-decls

# Library functions
WFLAGS += -Wformat=2
WFLAGS += -Wformat-security
WFLAGS += -Wunused-result
WFLAGS += -Wreturn-type

# Critical diagnostics
WFLAGS += -Werror=implicit-function-declaration
WFLAGS += -Werror=incompatible-pointer-types
WFLAGS += -Werror=return-type

# Strict verification mode
ifeq ($(STRICT),1)
    WFLAGS += -Werror
endif

# Protocol buffer generation
# -----------------------------
PROTOC := ./nanopb/generator/protoc

PROTO_FILES := $(wildcard $(SRC_DIR)/*.proto)

PROTO_SOURCES := $(PROTO_FILES:.proto=.pb.c)
PROTO_HEADERS := $(PROTO_FILES:.proto=.pb.h)

.PHONY: proto

proto: $(PROTO_SOURCES) $(PROTO_HEADERS)

%.pb.c %.pb.h &: %.proto
	$(PROTOC) --nanopb_out=. $<

# Project source files
# -----------------------------
PROJECT_SOURCES := $(shell find $(SRC_DIR) -type f -name '*.c' ! -name '*.pb.c' | sort)
PROJECT_HEADERS := $(shell find $(SRC_DIR) $(INC_DIR) -type f -name '*.h' ! -name '*.pb.h' | sort)

# FreeRTOS source files
# -----------------------------
FREERTOS_SOURCES := $(FREERTOS_SOURCE_DIR)/queue.c
FREERTOS_SOURCES += $(FREERTOS_SOURCE_DIR)/list.c
FREERTOS_SOURCES += $(FREERTOS_SOURCE_DIR)/tasks.c
FREERTOS_SOURCES += $(FREERTOS_SOURCE_DIR)/timers.c
FREERTOS_SOURCES += $(FREERTOS_SOURCE_DIR)/croutine.c
FREERTOS_SOURCES += $(FREERTOS_SOURCE_DIR)/event_groups.c
FREERTOS_SOURCES += $(FREERTOS_SOURCE_DIR)/stream_buffer.c
FREERTOS_SOURCES += $(FREERTOS_PORT_DIR)/port.c
FREERTOS_SOURCES += $(FREERTOS_MEM_DIR)/$(FREERTOS_HEAP).c

# External source files
# -----------------------------
NANOPB_SOURCES   := $(NANOPB_CORE)
TIVAWARE_SOURCES := $(DRIVERLIB_UTILS_DIR)/uartstdio.c

# Complete source list
# -----------------------------
EXTERNAL_SOURCES := $(FREERTOS_SOURCES)
EXTERNAL_SOURCES += $(NANOPB_SOURCES)
EXTERNAL_SOURCES += $(TIVAWARE_SOURCES)

SOURCES := $(PROJECT_SOURCES)
SOURCES += $(PROTO_SOURCES)
SOURCES += $(EXTERNAL_SOURCES)

# Unit testing directories and sources
# -----------------------------
TEST_DIR 								:= tests/unit
TEST_MOCK_DIR 					:= $(TEST_DIR)/mocks
TEST_FIXTURE_DIR 				:= $(TEST_DIR)/fixtures
TEST_TIVAWARE_DIR    		:= $(TEST_MOCK_DIR)/tivaware

TEST_BUILD_DIR 					:= build/tests
TEST_OBJ_DIR 	 					:= $(TEST_BUILD_DIR)/obj
TEST_BIN_DIR   					:= $(TEST_BUILD_DIR)/bin

# SerialPort production sources
TEST_SERIAL_PRODUCTION_SOURCES := src/littlebot_hal/interface/serial_port.c

# PWM production sources
TEST_PWM_PRODUCTION_SOURCES := src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.c

# Motor production source and unit-only PWM dependency
TEST_MOTOR_PRODUCTION_SOURCES := src/littlebot_hal/hardware_driver/motor_tm4c123_tivaware.c
TEST_MOTOR_PWM_MOCK_SOURCES := $(TEST_MOCK_DIR)/mock_pwm_dependency.c
TEST_MOTOR_ENCODER_MOCK_OBJECT := $(TEST_OBJ_DIR)/$(TEST_MOCK_DIR)/mock_encoder_dependency.o
TEST_MOTOR_DRIVER_OBJECT := $(TEST_OBJ_DIR)/src/littlebot_hal/interface/motor_driver.o
TEST_MOTOR_ADAPTER_OBJECT := $(TEST_OBJ_DIR)/src/littlebot_hal/hardware_driver/motor_tm4c123_adapter.o
TEST_MOTOR_ENCODER_FIXTURE_OBJECT := $(TEST_OBJ_DIR)/$(TEST_FIXTURE_DIR)/motor_encoder_cases.o

# Encoder production source (host profile variants; never change target flags).
TEST_ENCODER_PRODUCTION_SOURCE := src/littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.c
TEST_ENCODER_VARIANTS := cq qc disabled
TEST_ENCODER_PRODUCTION_OBJECTS := $(addprefix $(TEST_OBJ_DIR)/encoder/,$(addsuffix .o,$(TEST_ENCODER_VARIANTS)))
TEST_ENCODER_FIXTURE_OBJECT := $(TEST_OBJ_DIR)/$(TEST_FIXTURE_DIR)/encoder_tm4c123_cases.o
TEST_ENCODER_FLAGS_cq := -DENCODER_TM4C123_RIGHT_PROFILE=1 -DENCODER_TM4C123_LEFT_PROFILE=2
TEST_ENCODER_FLAGS_qc := -DENCODER_TM4C123_RIGHT_PROFILE=2 -DENCODER_TM4C123_LEFT_PROFILE=1
TEST_ENCODER_FLAGS_disabled := -DENCODER_TM4C123_RIGHT_PROFILE=0 -DENCODER_TM4C123_LEFT_PROFILE=0

# SerialPort mock sources
TEST_SERIAL_MOCK_SOURCES := $(wildcard $(TEST_MOCK_DIR)/mock_serial*.c)

# TivaWare mock sources
TEST_TIVAWARE_MOCK_SOURCES := $(wildcard $(TEST_TIVAWARE_DIR)/*.c)

# Component-specific fixtures
TEST_SERIAL_FIXTURE_SOURCES := $(wildcard $(TEST_FIXTURE_DIR)/serial_port_*.c)

TEST_PWM_FIXTURE_SOURCES := $(wildcard $(TEST_FIXTURE_DIR)/pwm_tm4c123_*.c)

# Unit test source discovery
TEST_SOURCES := $(wildcard $(TEST_DIR)/test_*.c)

# Test headers
TEST_HEADERS := $(wildcard $(TEST_DIR)/*.h)
TEST_HEADERS += $(wildcard $(TEST_MOCK_DIR)/*.h)
TEST_HEADERS += $(wildcard $(TEST_FIXTURE_DIR)/*.h)
TEST_HEADERS += $(wildcard $(TEST_TIVAWARE_DIR)/*.h)
TEST_HEADERS += $(wildcard $(TEST_TIVAWARE_DIR)/inc/*.h)
TEST_HEADERS += $(wildcard $(TEST_TIVAWARE_DIR)/driverlib/*.h)

# Unity sources
TEST_UNITY_SOURCES := $(UNITY_SRC_DIR)/unity.c

# Unit testing build artifacts
# -----------------------------
# SerialPort production objects
TEST_SERIAL_PRODUCTION_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_SERIAL_PRODUCTION_SOURCES))

# PWM production objects
TEST_PWM_PRODUCTION_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_PWM_PRODUCTION_SOURCES))

# Motor production and PWM dependency mock objects
TEST_MOTOR_PRODUCTION_OBJECTS := $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,$(TEST_MOTOR_PRODUCTION_SOURCES))
TEST_MOTOR_PWM_MOCK_OBJECTS := $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,$(TEST_MOTOR_PWM_MOCK_SOURCES))

# SerialPort mock objects
TEST_SERIAL_MOCK_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_SERIAL_MOCK_SOURCES))

# TivaWare mock objects
TEST_TIVAWARE_MOCK_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_TIVAWARE_MOCK_SOURCES))

# SerialPort fixture objects
TEST_SERIAL_FIXTURE_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_SERIAL_FIXTURE_SOURCES))

# PWM fixture objects
TEST_PWM_FIXTURE_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_PWM_FIXTURE_SOURCES))

# Unit test objects
TEST_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_SOURCES))

# Unity objects
TEST_UNITY_OBJECTS := \
    $(patsubst %.c,$(TEST_OBJ_DIR)/%.o,\
        $(TEST_UNITY_SOURCES))

# SerialPort mock verification
TEST_SERIAL_MOCK_VERIFICATION_OBJECTS := \
    $(TEST_SERIAL_MOCK_OBJECTS) \
    $(TEST_UNITY_OBJECTS)

# TivaWare mock verification
TEST_TIVAWARE_MOCK_VERIFICATION_OBJECTS := \
    $(TEST_TIVAWARE_MOCK_OBJECTS) \
    $(TEST_UNITY_OBJECTS)

# SerialPort production verification
TEST_SERIAL_VERIFICATION_OBJECTS := \
    $(TEST_SERIAL_PRODUCTION_OBJECTS) \
    $(TEST_SERIAL_MOCK_OBJECTS) \
    $(TEST_SERIAL_FIXTURE_OBJECTS) \
    $(TEST_UNITY_OBJECTS)

# PWM production verification
TEST_PWM_VERIFICATION_OBJECTS := \
    $(TEST_PWM_PRODUCTION_OBJECTS) \
    $(TEST_TIVAWARE_MOCK_OBJECTS) \
    $(TEST_PWM_FIXTURE_OBJECTS) \
    $(TEST_UNITY_OBJECTS)

# Motor unit verification: real Motor, mock PWM API and mock TivaWare.
TEST_MOTOR_VERIFICATION_OBJECTS := \
    $(TEST_MOTOR_ENCODER_MOCK_OBJECT) \
    $(TEST_MOTOR_PRODUCTION_OBJECTS) \
    $(TEST_MOTOR_PWM_MOCK_OBJECTS) \
    $(TEST_TIVAWARE_MOCK_OBJECTS) \
    $(TEST_UNITY_OBJECTS)

# Motor-PWM component verification: real Motor/PWM; Encoder dependency mocked.
TEST_MOTOR_PWM_VERIFICATION_OBJECTS := \
    $(TEST_MOTOR_ENCODER_MOCK_OBJECT) \
    $(TEST_MOTOR_PRODUCTION_OBJECTS) \
    $(TEST_PWM_PRODUCTION_OBJECTS) \
    $(TEST_TIVAWARE_MOCK_OBJECTS) \
    $(TEST_UNITY_OBJECTS)

# Complete object list
TEST_ALL_OBJECTS := \
    $(TEST_MOTOR_ENCODER_MOCK_OBJECT) \
    $(TEST_MOTOR_DRIVER_OBJECT) \
    $(TEST_MOTOR_ADAPTER_OBJECT) \
    $(TEST_MOTOR_ENCODER_FIXTURE_OBJECT) \
    $(TEST_ENCODER_PRODUCTION_OBJECTS) \
    $(TEST_ENCODER_FIXTURE_OBJECT) \
    $(TEST_MOTOR_PRODUCTION_OBJECTS) \
    $(TEST_MOTOR_PWM_MOCK_OBJECTS) \
    $(TEST_SERIAL_PRODUCTION_OBJECTS) \
    $(TEST_PWM_PRODUCTION_OBJECTS) \
    $(TEST_SERIAL_MOCK_OBJECTS) \
    $(TEST_TIVAWARE_MOCK_OBJECTS) \
    $(TEST_SERIAL_FIXTURE_OBJECTS) \
    $(TEST_PWM_FIXTURE_OBJECTS) \
    $(TEST_OBJECTS) \
    $(TEST_UNITY_OBJECTS)

# Test executables
TEST_EXECUTABLES := $(patsubst $(TEST_DIR)/%.c, $(TEST_BIN_DIR)/%, $(TEST_SOURCES))

# Component-specific test executables
TEST_SERIAL_EXECUTABLES := \
    $(filter $(TEST_BIN_DIR)/test_serial_port_% \
             $(TEST_BIN_DIR)/test_mock_serial_backend,\
             $(TEST_EXECUTABLES))

TEST_PWM_EXECUTABLES := \
    $(filter $(TEST_BIN_DIR)/test_pwm_tm4c123_% \
             $(TEST_BIN_DIR)/test_mock_tivaware,\
             $(TEST_EXECUTABLES))

TEST_MOTOR_EXECUTABLES := \
    $(filter $(TEST_BIN_DIR)/test_motor_tm4c123_% \
             $(TEST_BIN_DIR)/test_mock_pwm_dependency,$(TEST_EXECUTABLES))

TEST_MOTOR_PWM_EXECUTABLES := \
    $(filter $(TEST_BIN_DIR)/test_motor_pwm_%,$(TEST_EXECUTABLES))

TEST_ENCODER_EXECUTABLES := \
    $(filter $(TEST_BIN_DIR)/test_encoder_tm4c123_% $(TEST_BIN_DIR)/test_mock_qei,$(TEST_EXECUTABLES))

TEST_MOTOR_ENCODER_EXECUTABLES := \
    $(filter $(TEST_BIN_DIR)/test_motor_encoder_%,$(TEST_EXECUTABLES))
TEST_MOTOR_DRIVER_EXECUTABLE := $(TEST_BIN_DIR)/test_motor_driver_interface

# Default unit test selection
TEST_SELECTED_EXECUTABLES ?= $(TEST_EXECUTABLES)

# Coverage-specific test selection
ifeq ($(TEST_COVERAGE),1)

ifeq ($(COVERAGE_COMPONENT),serial)

TEST_SELECTED_EXECUTABLES := $(TEST_SERIAL_EXECUTABLES)

else ifeq ($(COVERAGE_COMPONENT),pwm)

TEST_SELECTED_EXECUTABLES := $(TEST_PWM_EXECUTABLES)

else ifeq ($(COVERAGE_COMPONENT),motor)

TEST_SELECTED_EXECUTABLES := $(TEST_MOTOR_EXECUTABLES) $(TEST_MOTOR_ENCODER_EXECUTABLES)

else ifeq ($(COVERAGE_COMPONENT),encoder)

TEST_SELECTED_EXECUTABLES := $(TEST_ENCODER_EXECUTABLES)

else ifeq ($(COVERAGE_COMPONENT),motor-driver)

TEST_SELECTED_EXECUTABLES := $(TEST_MOTOR_DRIVER_EXECUTABLE)

else ifeq ($(COVERAGE_COMPONENT),all)

TEST_SELECTED_EXECUTABLES := $(TEST_EXECUTABLES)

endif
endif						 

# Automatically generated dependencies
TEST_DEPENDENCIES := $(TEST_ALL_OBJECTS:.o=.d)

# Object files
# -----------------------------
PROJECT_OBJS := $(addprefix $(BUILD_DIR)/project/, $(PROJECT_SOURCES:.c=.o))
PROTO_OBJS := $(addprefix $(BUILD_DIR)/generated/, $(PROTO_SOURCES:.c=.o))
FREERTOS_OBJS := $(addprefix $(BUILD_DIR)/freertos/, $(patsubst $(FREERTOS_DIR)/%,%, \
                             $(FREERTOS_SOURCES:.c=.o)))
NANOPB_OBJS := $(addprefix $(BUILD_DIR)/nanopb/, $(notdir $(NANOPB_SOURCES:.c=.o)))
TIVAWARE_OBJS := $(addprefix $(BUILD_DIR)/tivaware/, $(notdir $(TIVAWARE_SOURCES:.c=.o)))

OBJS := $(PROJECT_OBJS)
OBJS += $(PROTO_OBJS)
OBJS += $(FREERTOS_OBJS)
OBJS += $(NANOPB_OBJS)
OBJS += $(TIVAWARE_OBJS)

DEPS := $(OBJS:.o=.d)

# Linker configuration
# -----------------------------
LDFLAGS := $(ARCHFLAGS)
LDFLAGS += -T$(LINKER_SCRIPT)
LDFLAGS += -nostartfiles
LDFLAGS += --specs=nosys.specs
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,-Map,$(MAP_FILE)
LDFLAGS += -Wl,--cref
LDFLAGS += -Wl,--print-memory-usage

LDLIBS := -L$(TIVAWARE_DIR)/driverlib/gcc
LDLIBS += -Wl,--start-group
LDLIBS += -ldriver
LDLIBS += -lc
LDLIBS += -lm
LDLIBS += -lgcc
LDLIBS += -lnosys
LDLIBS += -Wl,--end-group

# Project-owned source files
# -----------------------------
$(BUILD_DIR)/project/%.o: %.c $(PROTO_HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WFLAGS) $(DEPFLAGS) -c $< -o $@

# Generated source files
# -----------------------------
$(BUILD_DIR)/generated/%.o: %.c $(PROTO_HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

# FreeRTOS
# -----------------------------
$(BUILD_DIR)/freertos/%.o: $(FREERTOS_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

# nanopb
# -----------------------------
$(BUILD_DIR)/nanopb/%.o: $(NANOPB_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

# TivaWare
# -----------------------------
$(BUILD_DIR)/tivaware/%.o: $(DRIVERLIB_UTILS_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

# Unit testing compilation rules
# -----------------------------
# Compile project-owned test objects
$(TEST_OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) \
	    $(HOST_DEPFLAGS) -c $< -o $@

# Compile Unity as a third-party library
$(TEST_OBJ_DIR)/$(UNITY_SRC_DIR)/%.o: $(UNITY_SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(UNITY_CFLAGS) \
	    $(HOST_DEPFLAGS) -c $< -o $@

# SerialPort mock verification
$(TEST_BIN_DIR)/test_mock_serial_backend: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_mock_serial_backend.o \
    $(TEST_SERIAL_MOCK_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# TivaWare mock verification
$(TEST_BIN_DIR)/test_mock_tivaware: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_mock_tivaware.o \
    $(TEST_TIVAWARE_MOCK_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Production SerialPort verification
$(TEST_BIN_DIR)/test_serial_port_%: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_serial_port_%.o \
    $(TEST_SERIAL_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Production PWM backend verification
$(TEST_BIN_DIR)/test_pwm_tm4c123_%: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_pwm_tm4c123_%.o \
    $(TEST_PWM_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Unit-only PWM dependency self-test
$(TEST_BIN_DIR)/test_mock_pwm_dependency: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_mock_pwm_dependency.o \
    $(TEST_MOTOR_PWM_MOCK_OBJECTS) $(TEST_TIVAWARE_MOCK_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Isolated Motor unit tests
$(TEST_BIN_DIR)/test_motor_tm4c123_%: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_motor_tm4c123_%.o \
    $(TEST_MOTOR_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Real Motor-PWM component integration
$(TEST_BIN_DIR)/test_motor_pwm_%: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_motor_pwm_%.o \
    $(TEST_MOTOR_PWM_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Separate host-only Encoder objects prevent accidental profile mixing.
$(TEST_ENCODER_PRODUCTION_OBJECTS): $(TEST_OBJ_DIR)/encoder/%.o: $(TEST_ENCODER_PRODUCTION_SOURCE)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(TEST_ENCODER_FLAGS_$*) $(HOST_CFLAGS) \
	    $(HOST_DEPFLAGS) -c $< -o $@

$(TEST_BIN_DIR)/test_mock_qei: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_mock_qei.o $(TEST_TIVAWARE_MOCK_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

$(TEST_BIN_DIR)/test_encoder_tm4c123_disabled: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_encoder_tm4c123_disabled.o \
    $(TEST_OBJ_DIR)/encoder/disabled.o $(TEST_TIVAWARE_MOCK_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

$(TEST_BIN_DIR)/test_encoder_tm4c123_cq $(TEST_BIN_DIR)/test_encoder_tm4c123_qc: $(TEST_BIN_DIR)/test_encoder_tm4c123_%: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_encoder_tm4c123_%.o \
    $(TEST_OBJ_DIR)/encoder/%.o $(TEST_ENCODER_FIXTURE_OBJECT) $(TEST_TIVAWARE_MOCK_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Pure portable interface test; no concrete backend or TivaWare mock.
$(TEST_MOTOR_DRIVER_EXECUTABLE): $(TEST_OBJ_DIR)/$(TEST_DIR)/test_motor_driver_interface.o \
    $(TEST_MOTOR_DRIVER_OBJECT) $(TEST_UNITY_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Real Motor, Encoder and PWM with hardware substitutes and portable adapter.
$(TEST_BIN_DIR)/test_motor_encoder_cq $(TEST_BIN_DIR)/test_motor_encoder_qc: $(TEST_BIN_DIR)/test_motor_encoder_%: \
    $(TEST_OBJ_DIR)/$(TEST_DIR)/test_motor_encoder_%.o \
    $(TEST_OBJ_DIR)/encoder/%.o $(TEST_MOTOR_ENCODER_FIXTURE_OBJECT) \
    $(TEST_MOTOR_DRIVER_OBJECT) $(TEST_MOTOR_ADAPTER_OBJECT) \
    $(TEST_MOTOR_PRODUCTION_OBJECTS) $(TEST_PWM_PRODUCTION_OBJECTS) \
    $(TEST_TIVAWARE_MOCK_VERIFICATION_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_LDFLAGS) $^ $(HOST_LDLIBS) -o $@

# Preserve intermediate test objects
.SECONDARY: $(TEST_ALL_OBJECTS)

# Automatically generated dependencies
-include $(TEST_DEPENDENCIES)

# Automatically generated dependencies
# -----------------------------
-include $(DEPS)

# Main build targets
# -----------------------------
.PHONY: all debug release rebuild debug_rebuild size

all: $(BIN_IMAGE) size

$(ELF_IMAGE): $(OBJS) $(LINKER_SCRIPT)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

$(BIN_IMAGE): $(ELF_IMAGE)
	$(OBJCOPY) -O binary $< $@

debug:
	$(MAKE) BUILD_TYPE=debug all

release:
	$(MAKE) BUILD_TYPE=release all

rebuild:
	$(MAKE) clean
	$(MAKE) all

debug_rebuild:
	$(MAKE) BUILD_TYPE=debug rebuild

size: $(ELF_IMAGE)
	$(SIZE) $(ELF_IMAGE)

# Source code formatting
# -----------------------------
FORMAT_FILES := $(PROJECT_SOURCES) $(PROJECT_HEADERS)

.PHONY: format format-check format-check-file format-file

format:
	$(CLANG_FORMAT) -i $(FORMAT_FILES)

format-check:
	$(CLANG_FORMAT) --dry-run --Werror $(FORMAT_FILES)

format-check-file:
	@if [ -z "$(FILE)" ]; then \
	    echo "Usage: make format-check-file FILE=<path>"; \
	    exit 1; \
	fi
	@if [ ! -f "$(FILE)" ]; then \
	    echo "Error: file not found: $(FILE)"; \
	    exit 1; \
	fi
	$(CLANG_FORMAT) --dry-run --Werror "$(FILE)"

format-file:
	@if [ -z "$(FILE)" ]; then \
	    echo "Usage: make format-file FILE=<path>"; \
	    exit 1; \
	fi
	@if [ ! -f "$(FILE)" ]; then \
	    echo "Error: file not found: $(FILE)"; \
	    exit 1; \
	fi
	$(CLANG_FORMAT) -i "$(FILE)"

# Compilation database
# -----------------------------
COMPILE_DB := compile_commands.json

.PHONY: compile-db

compile-db:
	$(MAKE) clean_obj
	$(BEAR) --output $(COMPILE_DB) -- $(MAKE) BUILD_TYPE=$(BUILD_TYPE) all

# Static analysis
# -----------------------------
# Defer flag expansion to avoid invoking the ARM compiler
# during Makefile parsing and dependency installation.
CLANG_TIDY_FLAGS = -p .
CLANG_TIDY_FLAGS += --extra-arg=--target=arm-none-eabi
CLANG_TIDY_FLAGS += --extra-arg=--sysroot=$(ARM_SYSROOT)
CLANG_TIDY_FLAGS += --extra-arg=-isystem
CLANG_TIDY_FLAGS += --extra-arg=$(ARM_SYSROOT)/include
CLANG_TIDY_FLAGS += --extra-arg=-Wno-unknown-warning-option

TIDY_FLAGS ?=

.PHONY: tidy tidy-config tidy-file

tidy-config:
	$(CLANG_TIDY) --verify-config

tidy:
	@test -s $(COMPILE_DB) || { echo "Run 'make compile-db' first."; exit 1; }
	$(CLANG_TIDY) -p . $(TIDY_FLAGS) $(CLANG_TIDY_FLAGS) $(PROJECT_SOURCES)

tidy-file:
	@test -n "$(FILE)" || { echo "Specify FILE=<source-file>"; exit 1; }
	@test -s $(COMPILE_DB) || { echo "Run 'make compile-db' first."; exit 1; }
	$(CLANG_TIDY) -p . $(TIDY_FLAGS) $(CLANG_TIDY_FLAGS) $(FILE)


# Unit testing targets
# -----------------------------
.PHONY: test
.PHONY: test-build
.PHONY: test-run
.PHONY: test-file
.PHONY: test-clean
.PHONY: test-rebuild
.PHONY: test-serial
.PHONY: test-pwm
.PHONY: test-mock-tivaware
.PHONY: test-motor
.PHONY: test-encoder
.PHONY: test-motor-driver
.PHONY: test-motor-encoder
.PHONY: test-mock-qei
.PHONY: test-motor-pwm
.PHONY: test-mock-pwm-dependency

# Default unit test execution
test: test-run

# Build selected unit test executables
test-build: $(TEST_SELECTED_EXECUTABLES)
	@test -n "$(strip $(TEST_SELECTED_EXECUTABLES))" || { \
	    echo "No unit tests selected."; \
	    exit 1; \
	}
	@echo "Unit test build completed."

# Execute selected unit test executables
test-run: test-build
	$(RUN_SELECTED_TESTS)

define RUN_SELECTED_TESTS
	@test -n "$(strip $(TEST_SELECTED_EXECUTABLES))" || { echo "No tests selected."; exit 1; }
	@failed=0; \
	total=0; \
	for executable in $(TEST_SELECTED_EXECUTABLES); do \
	    total=$$((total + 1)); \
	    echo ""; \
	    echo "[ RUN  ] $$executable"; \
	    if "$$executable"; then \
	        echo "[ PASS ] $$executable"; \
	    else \
	        echo "[ FAIL ] $$executable"; \
	        failed=$$((failed + 1)); \
	    fi; \
	done; \
	echo ""; \
	echo "================================"; \
	echo "Unit test execution summary"; \
	echo "================================"; \
	echo "Executables: $$total"; \
	echo "Passed:      $$((total - failed))"; \
	echo "Failed:      $$failed"; \
	test "$$failed" -eq 0
endef

# Execute a selected unit test source file
test-file:
	@test -n "$(FILE)" || { \
	    echo "Specify FILE=<test-source-file>"; \
	    exit 1; \
	}
	@test -f "$(FILE)" || { \
	    echo "Test source file not found: $(FILE)"; \
	    exit 1; \
	}
	@test -n "$(filter $(FILE),$(TEST_SOURCES))" || { \
	    echo "FILE must be a discovered unit test."; \
	    exit 1; \
	}
	$(MAKE) test-run \
	    TEST_SELECTED_EXECUTABLES="$(TEST_BIN_DIR)/$(basename $(notdir $(FILE)))"

# Execute SerialPort verification
test-serial: private override TEST_SELECTED_EXECUTABLES := $(TEST_SERIAL_EXECUTABLES)
test-serial: $(TEST_SERIAL_EXECUTABLES)
	$(RUN_SELECTED_TESTS)

# Execute PWM verification
test-pwm: private override TEST_SELECTED_EXECUTABLES := $(TEST_PWM_EXECUTABLES)
test-pwm: $(TEST_PWM_EXECUTABLES)
	$(RUN_SELECTED_TESTS)

# Execute TivaWare mock verification
test-mock-tivaware: private override TEST_SELECTED_EXECUTABLES := $(TEST_BIN_DIR)/test_mock_tivaware
test-mock-tivaware: $(TEST_BIN_DIR)/test_mock_tivaware
	$(RUN_SELECTED_TESTS)

# Execute isolated Motor tests (including dependency mock self-test)
test-motor: private override TEST_SELECTED_EXECUTABLES := $(TEST_MOTOR_EXECUTABLES)
test-motor: $(TEST_MOTOR_EXECUTABLES)
	$(RUN_SELECTED_TESTS)

# Execute production Motor-PWM component integration tests
test-motor-pwm: private override TEST_SELECTED_EXECUTABLES := $(TEST_MOTOR_PWM_EXECUTABLES)
test-motor-pwm: $(TEST_MOTOR_PWM_EXECUTABLES)
	$(RUN_SELECTED_TESTS)

test-mock-pwm-dependency: private override TEST_SELECTED_EXECUTABLES := $(TEST_BIN_DIR)/test_mock_pwm_dependency
test-mock-pwm-dependency: $(TEST_BIN_DIR)/test_mock_pwm_dependency
	$(RUN_SELECTED_TESTS)

# Execute Encoder units across synthetic profile variants and mock self-tests.
test-encoder: private override TEST_SELECTED_EXECUTABLES := $(TEST_ENCODER_EXECUTABLES)
test-encoder: $(TEST_ENCODER_EXECUTABLES)
	$(RUN_SELECTED_TESTS)

test-mock-qei: private override TEST_SELECTED_EXECUTABLES := $(TEST_BIN_DIR)/test_mock_qei
test-mock-qei: $(TEST_BIN_DIR)/test_mock_qei
	$(RUN_SELECTED_TESTS)

# Portable interface and real component integration.
test-motor-driver: private override TEST_SELECTED_EXECUTABLES := $(TEST_MOTOR_DRIVER_EXECUTABLE)
test-motor-driver: $(TEST_MOTOR_DRIVER_EXECUTABLE)
	$(RUN_SELECTED_TESTS)

test-motor-encoder: private override TEST_SELECTED_EXECUTABLES := $(TEST_MOTOR_ENCODER_EXECUTABLES)
test-motor-encoder: $(TEST_MOTOR_ENCODER_EXECUTABLES)
	$(RUN_SELECTED_TESTS)

# Remove unit testing build artifacts
test-clean:
	$(RM) -r $(TEST_BUILD_DIR)

# Clean, rebuild and execute unit tests
test-rebuild:
	$(MAKE) test-clean
	$(MAKE) test

# Code coverage
# -----------------------------
.PHONY: coverage
.PHONY: coverage-serial
.PHONY: coverage-pwm
.PHONY: coverage-motor
.PHONY: coverage-encoder
.PHONY: coverage-motor-driver
.PHONY: coverage-build
.PHONY: coverage-run
.PHONY: coverage-report
.PHONY: coverage-check
.PHONY: coverage-clean
.PHONY: coverage-clean-all
.PHONY: coverage-view

# Complete coverage verification
coverage:
	$(MAKE) coverage-clean
	$(MAKE) coverage-run
	$(MAKE) coverage-report
	$(MAKE) coverage-check

# SerialPort coverage verification
coverage-serial:
	$(MAKE) coverage COVERAGE_COMPONENT=serial

# PWM backend coverage verification
coverage-pwm:
	$(MAKE) coverage COVERAGE_COMPONENT=pwm

# Motor structural coverage (unit and component) (baseline target: 85% line/branch)
coverage-motor:
	$(MAKE) coverage COVERAGE_COMPONENT=motor

# Encoder structural coverage (baseline target: 85% line/branch)
coverage-encoder:
	$(MAKE) coverage COVERAGE_COMPONENT=encoder

coverage-motor-driver:
	$(MAKE) coverage COVERAGE_COMPONENT=motor-driver

# Build instrumented unit test executables
coverage-build:
	$(MAKE) test-build \
	    TEST_BUILD_DIR="$(COVERAGE_BUILD_DIR)" \
	    TEST_COVERAGE=1 \
	    TEST_SANITIZE=0 \
	    COVERAGE_COMPONENT="$(COVERAGE_COMPONENT)"

# Execute instrumented unit tests
coverage-run: coverage-build
	find "$(COVERAGE_BUILD_DIR)" -name '*.gcda' -delete
	$(MAKE) test-run \
	    TEST_BUILD_DIR="$(COVERAGE_BUILD_DIR)" \
	    TEST_COVERAGE=1 \
	    TEST_SANITIZE=0 \
	    COVERAGE_COMPONENT="$(COVERAGE_COMPONENT)"

# Generate coverage reports
coverage-report:
	@test -d "$(COVERAGE_BUILD_DIR)" || { \
	    echo "Run 'make coverage-run' first."; \
	    exit 1; \
	}
	@mkdir -p "$(COVERAGE_REPORT_DIR)"
	$(GCOVR) $(COVERAGE_FLAGS) \
	    "$(COVERAGE_BUILD_DIR)" \
	    --print-summary \
	    --html-details "$(COVERAGE_REPORT_DIR)/index.html" \
	    --xml "$(COVERAGE_REPORT_DIR)/coverage.xml" \
	    --xml-pretty

# Verify coverage acceptance criteria
coverage-check:
	@test -d "$(COVERAGE_BUILD_DIR)" || { \
	    echo "Run 'make coverage-run' first."; \
	    exit 1; \
	}
	$(GCOVR) $(COVERAGE_FLAGS) \
	    "$(COVERAGE_BUILD_DIR)" \
	    --print-summary \
	    --fail-under-line $(COVERAGE_LINE_MIN) \
	    --fail-under-branch $(COVERAGE_BRANCH_MIN)

# Remove selected component coverage artifacts
coverage-clean:
	$(RM) -r "$(COVERAGE_BUILD_DIR)"

# Remove all coverage artifacts
coverage-clean-all:
	$(RM) -r "$(COVERAGE_ROOT_DIR)"

# Open selected component coverage report
coverage-view:
	@test -f "$(COVERAGE_REPORT_DIR)/index.html" || { \
	    echo "Coverage report not found."; \
	    echo "Run 'make coverage' first."; \
	    exit 1; \
	}
	$(BROWSER) "$(COVERAGE_REPORT_DIR)/index.html"

# Code quality verification
# -----------------------------
.PHONY: check

check:
	$(MAKE) format-check
	$(MAKE) tidy-config
	$(MAKE) STRICT=1 compile-db
	$(MAKE) tidy
	$(MAKE) test

# Cleanup
# -----------------------------
.PHONY: clean_obj clean_intermediate clean distclean

clean_obj:
	$(RM) -r $(BUILD_DIR)/project
	$(RM) -r $(BUILD_DIR)/generated
	$(RM) -r $(BUILD_DIR)/freertos
	$(RM) -r $(BUILD_DIR)/nanopb
	$(RM) -r $(BUILD_DIR)/tivaware

clean_intermediate: clean_obj
	$(RM) $(ELF_IMAGE) $(MAP_FILE)

clean:
	$(RM) -r $(BUILD_DIR)

distclean:
	$(RM) -r build
	$(RM) $(PROTO_SOURCES) $(PROTO_HEADERS)
	$(RM) $(COMPILE_DB)

# Documentation generation
# -----------------------------------------------------------------------------
.PHONY: docs docs-doxygen docs-sphinx docs-check

docs: docs-sphinx

docs-doxygen:
	@echo "Generating documentation with Doxygen..."
	@command -v $(DOXYGEN) >/dev/null 2>&1 || { \
		echo "Error: Doxygen is not installed."; \
		exit 1; \
	}
	$(DOXYGEN) $(DOXYGEN_CONFIG)
	@echo "Doxygen documentation generated."

docs-sphinx: docs-doxygen
	@echo "Generating documentation with Sphinx..."
	@command -v $(SPHINX_BUILD) >/dev/null 2>&1 || { \
		echo "Error: Sphinx is not installed."; \
		exit 1; \
	}
	$(SPHINX_BUILD) -b html $(SPHINX_FLAGS) \
		$(SPHINX_SOURCE) $(SPHINX_HTML)
	@echo "Sphinx documentation generated in $(SPHINX_HTML)/"

docs-check:
	$(MAKE) docs-sphinx SPHINX_FLAGS="$(SPHINX_FLAGS) -W --keep-going"

# Documentation cleaning
# -----------------------------

.PHONY: docs-clean docs-doxygen-clean docs-sphinx-clean

docs-clean: docs-doxygen-clean docs-sphinx-clean
	@echo "All generated documentation cleaned."

docs-doxygen-clean:
	@echo "Cleaning Doxygen documentation..."
	@rm -rf $(DOXYGEN_HTML) \
		$(DOXYGEN_XML) \
		$(DOCS_DIR)/latex \
		$(DOCS_DIR)/man \
		$(DOCS_DIR)/rtf

docs-sphinx-clean:
	@echo "Cleaning Sphinx documentation..."
	@rm -rf $(SPHINX_OUTPUT)

# Documentation visualization
# -----------------------------
.PHONY: docs-view docs-doxygen-view docs-sphinx-view

docs-view: docs-sphinx-view

docs-doxygen-view: docs-doxygen
	@if command -v $(BROWSER) >/dev/null 2>&1; then \
		$(BROWSER) "$(DOXYGEN_HTML)/index.html"; \
	else \
		echo "Open $(DOXYGEN_HTML)/index.html in your browser."; \
	fi

docs-sphinx-view: docs-sphinx
	@if command -v $(BROWSER) >/dev/null 2>&1; then \
		$(BROWSER) "$(SPHINX_HTML)/index.html"; \
	else \
		echo "Open $(SPHINX_HTML)/index.html in your browser."; \
	fi

# Help
# -----------------------------
.PHONY: help

help:
	@echo "Littlebot Firmware Build System"
	@echo "================================"
	@echo ""
	@echo "Firmware build targets:"
	@echo "  all                  Build selected configuration"
	@echo "  debug                Build debug configuration"
	@echo "  release              Build release configuration"
	@echo "  rebuild              Clean and rebuild"
	@echo "  debug_rebuild        Rebuild debug configuration"
	@echo "  size                 Display firmware size"
	@echo "  proto                Generate protobuf sources"
	@echo ""
	@echo "Code quality targets:"
	@echo "  format               Format project and test source code"
	@echo "  format-check         Verify source formatting"
	@echo "  compile-db           Generate firmware compilation database"
	@echo "  tidy-config          Validate Clang-Tidy configuration"
	@echo "  tidy                 Analyze firmware source code"
	@echo "  tidy-file            Analyze a selected source file"
	@echo "  check                Run complete code quality verification"
	@echo ""
	@echo "Unit testing targets:"
	@echo "  test                 Build and execute all host tests"
	@echo "  test-build           Compile and link all unit tests"
	@echo "  test-motor           Execute isolated Motor unit tests"
	@echo "  test-encoder         Execute Encoder unit tests and mock verification"
	@echo "  test-motor-driver    Execute portable MotorDriver unit tests"
	@echo "  test-motor-encoder   Execute real Motor-Encoder-PWM integration"
	@echo "  test-mock-qei        Verify QEI/GPIO dependency mock"
	@echo "  test-motor-pwm       Execute Motor-PWM component integration tests"
	@echo "  test-mock-pwm-dependency  Verify PWM dependency mock"
	@echo "  test-run             Build and execute selected host tests"
	@echo "  test-file            Build and execute a selected unit test"
	@echo "  test-clean           Remove unit testing build artifacts"
	@echo "  test-rebuild         Clean, build and execute all unit tests"
	@echo ""
	@echo "Code coverage targets:"
	@echo "  coverage             Verify all supported components"
	@echo "  coverage-serial      Verify SerialPort coverage"
	@echo "  coverage-pwm         Verify PWM backend coverage"
	@echo "  coverage-motor       Verify Motor coverage (unit and component) (85% target)"
	@echo "  coverage-encoder     Verify Encoder coverage (85% target)"
	@echo "  coverage-motor-driver Verify portable MotorDriver coverage (85% target)"
	@echo "  coverage-build       Build instrumented unit tests"
	@echo "  coverage-run         Execute instrumented unit tests"
	@echo "  coverage-report      Generate HTML and XML reports"
	@echo "  coverage-check       Enforce coverage thresholds"
	@echo "  coverage-clean       Remove selected coverage artifacts"
	@echo "  coverage-clean-all   Remove all coverage artifacts"
	@echo "  coverage-view        Open selected coverage report"
	@echo ""
	@echo "Coverage options:"
	@echo "  COVERAGE_COMPONENT=all|serial|pwm|motor|encoder|motor-driver"
	@echo "  COVERAGE_LINE_MIN=<percentage>"
	@echo "  COVERAGE_BRANCH_MIN=<percentage>"
	@echo "  GCOV=<command>"
	@echo "  GCOVR=<command>"
	@echo ""
	@echo "Cleanup targets:"
	@echo "  clean_obj            Remove firmware object files"
	@echo "  clean_intermediate   Remove firmware intermediate files"
	@echo "  clean                Remove selected firmware build"
	@echo "  distclean            Remove all build and generated protobuf files"
	@echo ""
	@echo "Documentation targets:"
	@echo "  docs                 Generate complete documentation"
	@echo "  docs-doxygen         Generate Doxygen documentation"
	@echo "  docs-sphinx          Generate Sphinx documentation"
	@echo "  docs-check           Build documentation with strict warnings"
	@echo "  docs-view            Generate and open Sphinx documentation"
	@echo "  docs-doxygen-view    Generate and open Doxygen documentation"
	@echo "  docs-sphinx-view     Generate and open Sphinx documentation"
	@echo "  docs-clean           Remove all generated documentation"
	@echo "  docs-doxygen-clean   Remove Doxygen documentation"
	@echo "  docs-sphinx-clean    Remove Sphinx documentation"
	@echo ""
	@echo "Firmware build options:"
	@echo "  BUILD_TYPE=debug|release  Select firmware configuration"
	@echo "  STRICT=0|1                Treat firmware warnings as errors"
	@echo "  TOOLCHAIN=<prefix>        Select cross-compiler prefix"
	@echo "  FREERTOS_HEAP=<heap>       Select FreeRTOS heap implementation"
	@echo ""
	@echo "Unit testing options:"
	@echo "  HOST_CC=<compiler>        Select native C compiler"
	@echo "  TEST_SANITIZE=0|1          Disable or enable runtime sanitizers"
	@echo "  FILE=<path>                Select a unit test source file"
	@echo ""
	@echo "Static analysis options:"
	@echo "  FILE=<path>                Select a source file for analysis"
	@echo "  TIDY_FLAGS=<flags>         Additional Clang-Tidy arguments"
	@echo ""
	@echo "Documentation options:"
	@echo "  SPHINX_FLAGS=<flags>       Additional Sphinx arguments"
	@echo "  BROWSER=<command>          Select documentation browser"
	@echo ""
	@echo "Examples:"
	@echo "  make all"
	@echo "  make BUILD_TYPE=debug STRICT=1 all"
	@echo "  make test"
	@echo "  make -j8 test"
	@echo "  make test-build"
	@echo "  make test-file FILE=tests/unit/test_serial_port_lifecycle.c"
	@echo "  make test-rebuild TEST_SANITIZE=0"
	@echo "  make test-rebuild HOST_CC=clang"
	@echo "  make tidy-file FILE=src/littlebot_hal/interface/serial_port.c"
	@echo "  make docs-check"
	@echo "  make check"
	@echo ""
