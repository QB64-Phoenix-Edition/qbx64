# QBX64 Compiler & IDE
# Copyright (c) 2026 Samuel Gomes

# =============================================================================
# Configuration
# =============================================================================
CXX             ?= c++
AR              ?= ar
CLANG_FORMAT    ?= clang-format
BASIC_FORMATTER ?= og/qb64pe/qb64pe
RELEASE         ?= 0

# =============================================================================
# Platform Detection
# =============================================================================
ifeq ($(OS),Windows_NT)
	HOST_OS_RAW   := Windows_NT
	HOST_ARCH_RAW := $(if $(PROCESSOR_ARCHITEW6432),$(PROCESSOR_ARCHITEW6432),$(PROCESSOR_ARCHITECTURE))
else
	HOST_OS_RAW   := $(shell uname -s)
	HOST_ARCH_RAW := $(shell uname -m)
endif

ifneq ($(filter Windows_NT MINGW% MSYS% CYGWIN%,$(HOST_OS_RAW)),)
	OS_NAME  := Windows
	OS_DIR   := windows
	EXE      := .exe
	RM       := del /q
	FIXPATH  = $(subst /,\,$1)
	MKDIR_P  = if not exist "$(call FIXPATH,$1)" mkdir "$(call FIXPATH,$1)"
	CXXLIBS  := -static-libgcc -static-libstdc++ -mconsole
else ifneq ($(filter Darwin,$(HOST_OS_RAW)),)
	OS_NAME  := Darwin
	OS_DIR   := macos
	EXE      :=
	RM       := rm -f
	FIXPATH  = $1
	MKDIR_P  = mkdir -p $1
	CXXLIBS  :=
else ifneq ($(filter Linux,$(HOST_OS_RAW)),)
	OS_NAME  := Linux
	OS_DIR   := linux
	EXE      :=
	RM       := rm -f
	FIXPATH  = $1
	MKDIR_P  = mkdir -p $1
	CXXLIBS  :=
else
	$(error Unsupported OS: $(HOST_OS_RAW))
endif

ifneq ($(filter x86_64 X86_64 amd64 AMD64 x64 X64,$(HOST_ARCH_RAW)),)
	ARCH_DIR := x86-64
else ifneq ($(filter aarch64 AARCH64 arm64 ARM64 arm64e ARM64E,$(HOST_ARCH_RAW)),)
	ARCH_DIR := aarch64
else
	$(error Unsupported architecture: $(HOST_ARCH_RAW))
endif

# =============================================================================
# Compiler & Linker Flags
# =============================================================================
CXXFLAGS := -std=gnu++20 -Wall -Wextra -MMD -Ilib/src

ifeq ($(RELEASE),1)
	CXXFLAGS += -O3 -DNDEBUG
	CXXLIBS  += -s
endif

CXXLIBS += $(CXXLIBS_EXTRA)

# =============================================================================
# Build Paths
# =============================================================================
RTL_DIR    := lib/rtl/$(ARCH_DIR)/$(OS_DIR)
RTL_TARGET := $(RTL_DIR)/libqbx64.a
RTL_SRCS   := $(wildcard lib/src/*.cpp)
RTL_OBJS   := $(RTL_SRCS:.cpp=.o)

# =============================================================================
# Targets: Runtime Library
# =============================================================================
runtime: $(RTL_TARGET)

$(RTL_TARGET): $(RTL_OBJS)
	@$(call MKDIR_P,$(RTL_DIR))
	$(AR) rcs $@ $^

lib/src/%.o: lib/src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# =============================================================================
# Targets: C++ Compiler (qbc)
# =============================================================================
COMPILER_BIN  := qbc$(EXE)
COMPILER_SRCS := src/qbc.cpp
COMPILER_HDRS := $(wildcard src/compiler/*.hpp)
COMPILER_FLAGS := $(CXXFLAGS) -Isrc/compiler -Ilib/src

compiler: $(COMPILER_BIN)

$(COMPILER_BIN): $(COMPILER_SRCS) $(COMPILER_HDRS)
	$(CXX) $(COMPILER_FLAGS) -o $@ $(COMPILER_SRCS) $(CXXLIBS)

# =============================================================================
# Targets: BASIC IDE (qbx64)
# =============================================================================
IDE_BIN   := qbx64$(EXE)
IDE_FLAGS := -x -e -w -q

ifeq ($(RELEASE),1)
IDE_FLAGS += -f:OptimizeCppProgram=true
endif

ide: $(COMPILER_BIN)
	og/qb64pe/qb64pe $(IDE_FLAGS) src/qbx64.bas -o $(IDE_BIN)

# =============================================================================
# Targets: Testing
# =============================================================================
ifeq ($(OS_NAME),Windows)
TEST_CMD := pwsh -NoProfile -ExecutionPolicy Bypass -File ./tests/run_tests.ps1
else
TEST_CMD := ./tests/run_tests.sh
endif

test: compiler
	$(TEST_CMD)

# =============================================================================
# Targets: Code Formatting
# =============================================================================
format: format-cpp format-basic

format-cpp:
	@command -v $(CLANG_FORMAT) >/dev/null 2>&1 || { echo "clang-format not found"; exit 1; }
	@find src lib/src -type f \( -name '*.cpp' -o -name '*.hpp' \) -print0 | xargs -0 -r $(CLANG_FORMAT) -i --style=file

format-basic:
	@test -x "$(BASIC_FORMATTER)" || { echo "BASIC formatter not found"; exit 1; }
	@find src inc -type f \( -name '*.bas' -o -name '*.bi' -o -name '*.bm' \) -exec $(BASIC_FORMATTER) -y {} -o {} \;

# =============================================================================
# Targets: Main
# =============================================================================
all: runtime compiler ide

release: clean
	$(MAKE) RELEASE=1 all

clean:
	-$(RM) $(call FIXPATH,$(COMPILER_BIN))
	-$(RM) $(call FIXPATH,$(IDE_BIN))
	-$(RM) $(call FIXPATH,$(RTL_TARGET))
	-$(RM) $(call FIXPATH,$(RTL_OBJS))
	-$(RM) $(call FIXPATH,$(RTL_OBJS:.o=.d))

.PHONY: all runtime compiler ide test format format-cpp format-basic release clean
