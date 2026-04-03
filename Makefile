# QBX64 Compiler
# Copyright (c) 2026 Samuel Gomes

CXX ?= c++
AR  ?= ar
CLANG_FORMAT ?= clang-format
BASIC_FORMATTER ?= og/qb64pe/qb64pe
RELEASE ?= 0
CXXFLAGS_COMMON := -std=gnu++20 -Wall -Wextra -MMD
ifeq ($(RELEASE),1)
CXXFLAGS_COMMON += -O3 -DNDEBUG
CXXLIBS += -s
endif
CXXFLAGS := $(CXXFLAGS_COMMON) -Ilib/src
CXXLIBS += $(CXXLIBS_EXTRA)

CPP_FORMAT_DIRS := src lib/src
BASIC_FORMAT_DIRS := src inc

ifeq ($(OS),Windows_NT)
	HOST_OS_RAW   := Windows_NT
	HOST_ARCH_RAW := $(if $(PROCESSOR_ARCHITEW6432),$(PROCESSOR_ARCHITEW6432),$(PROCESSOR_ARCHITECTURE))
else
	HOST_OS_RAW   := $(shell uname -s)
	HOST_ARCH_RAW := $(shell uname -m)
endif

ifneq ($(filter Windows_NT MINGW% MSYS% CYGWIN%,$(HOST_OS_RAW)),)
	OS_NAME := Windows
	OS_DIR := windows
	EXE := .exe
	SOEXT := dll
	RM := del /q
	FIXPATH = $(subst /,\,$1)
	MKDIR_P = if not exist "$(call FIXPATH,$1)" mkdir "$(call FIXPATH,$1)"
	CXXLIBS += -static-libgcc -static-libstdc++ -mconsole
else ifneq ($(filter Darwin,$(HOST_OS_RAW)),)
	OS_NAME := Darwin
	OS_DIR := macos
	EXE :=
	SOEXT := dylib
	RM := rm -f
	FIXPATH = $1
	MKDIR_P = mkdir -p $1
	CXXLIBS_RELEASE += -s
else ifneq ($(filter Linux,$(HOST_OS_RAW)),)
	OS_NAME := Linux
	OS_DIR := linux
	EXE :=
	SOEXT := so
	RM := rm -f
	FIXPATH = $1
	MKDIR_P = mkdir -p $1
else
	$(error Unsupported host OS '$(HOST_OS_RAW)')
endif

ifneq ($(filter x86_64 X86_64 amd64 AMD64 x64 X64,$(HOST_ARCH_RAW)),)
	ARCH_DIR := x86-64
else ifneq ($(filter aarch64 AARCH64 arm64 ARM64 arm64e ARM64E,$(HOST_ARCH_RAW)),)
	ARCH_DIR := aarch64
else
	$(error Unsupported host architecture '$(HOST_ARCH_RAW)'; expected x86-64 or aarch64 family)
endif

RTL_DIR    := lib/rtl/$(ARCH_DIR)/$(OS_DIR)
RTL_TARGET := $(RTL_DIR)/libqbx64.a
RTL_SRCS   := $(wildcard lib/src/*.cpp)
RTL_OBJS   := $(RTL_SRCS:.cpp=.o)

runtime: $(RTL_TARGET)

$(RTL_TARGET): $(RTL_OBJS)
	@$(call MKDIR_P,$(RTL_DIR))
	$(AR) rcs $@ $^

lib/src/%.o: lib/src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

COMPILER_BIN  := qbc$(EXE)
COMPILER_SRCS := src/qbc.cpp
COMPILER_HDRS := $(wildcard src/compiler/*.hpp)
COMPILER_CXXFLAGS := $(CXXFLAGS_COMMON) -Isrc/compiler -Ilib/src

IDE_BIN := qbx64$(EXE)

compiler: $(COMPILER_BIN)

$(COMPILER_BIN): $(COMPILER_SRCS) $(COMPILER_HDRS)
	$(CXX) $(COMPILER_CXXFLAGS) -o $@ $(COMPILER_SRCS) $(CXXLIBS)

BASIC_IDE_SRCS := src/qbx64.bas \
	$(wildcard src/compiler_basic/*.bi) \
	$(wildcard src/ide/*.bi) \
	$(wildcard src/ide/tui/*.bi)

ifeq ($(RELEASE),1)
BASIC_IDE_FLAGS := -f:OptimizeCppProgram=true
else
BASIC_IDE_FLAGS :=
endif

ide: $(COMPILER_BIN)
	og/qb64pe/qb64pe -x -e -w -q $(BASIC_IDE_FLAGS) src/qbx64.bas -o $(IDE_BIN)

ifeq ($(OS_NAME),Windows)
TEST_CMD := pwsh -NoProfile -ExecutionPolicy Bypass -File ./tests/run_tests.ps1
else
TEST_CMD := ./tests/run_tests.sh
endif

test: compiler
	$(TEST_CMD)

format: format-cpp format-basic

format-cpp:
	@command -v $(CLANG_FORMAT) >/dev/null 2>&1 || { echo "clang-format not found: $(CLANG_FORMAT)"; exit 1; }
	@find $(CPP_FORMAT_DIRS) -type f \( -name '*.cpp' -o -name '*.hpp' \) -print0 | xargs -0 -r $(CLANG_FORMAT) -i --style=file

format-basic:
	@test -x "$(BASIC_FORMATTER)" || { echo "BASIC formatter not found/executable: $(BASIC_FORMATTER)"; exit 1; }
	@find $(BASIC_FORMAT_DIRS) -type f \( -name '*.bas' -o -name '*.bi' -o -name '*.bm' \) -exec $(BASIC_FORMATTER) -y {} -o {} \;

print-host:
	@echo HOST_OS_RAW=$(HOST_OS_RAW)
	@echo HOST_ARCH_RAW=$(HOST_ARCH_RAW)
	@echo OS_NAME=$(OS_NAME)
	@echo OS_DIR=$(OS_DIR)
	@echo ARCH_DIR=$(ARCH_DIR)

all: runtime compiler ide

release: clean
	$(MAKE) RELEASE=1 all

clean:
	-$(RM) $(call FIXPATH,$(COMPILER_BIN))
	-$(RM) $(call FIXPATH,$(IDE_BIN))
	-$(RM) $(call FIXPATH,$(RTL_TARGET))
	-$(RM) $(call FIXPATH,$(RTL_OBJS))
	-$(RM) $(call FIXPATH,$(RTL_OBJS:.o=.d))

.PHONY: all runtime compiler ide test format format-cpp format-basic print-host release clean
