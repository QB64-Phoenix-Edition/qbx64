# QBX64 Compiler
# Copyright (c) 2026, QB64 Phoenix Edition Team

CXX := clang++
CC := clang
AR := llvm-ar
CLANG_FORMAT ?= clang-format
RELEASE ?= 0
DEBUG ?= 0
CLEAN_BUILD = rm -rf ./build

.DEFAULT_GOAL := all

ifneq ($(RELEASE),0)
    $(info Mode: Release)
else
    $(info Mode: Debug)
endif

ifeq ($(OS),Windows_NT)
    HOST_OS_RAW := Windows_NT
    HOST_ARCH_RAW := $(if $(PROCESSOR_ARCHITEW6432),$(PROCESSOR_ARCHITEW6432),$(PROCESSOR_ARCHITECTURE))
else
    HOST_OS_RAW := $(shell uname -s)
    HOST_ARCH_RAW := $(shell uname -m)
endif

ifneq ($(filter Windows_NT MINGW% MSYS% CYGWIN%,$(HOST_OS_RAW)),)
    SHELL := cmd.exe
    $(info OS: Windows)
    OS_NAME := Windows
    EXE := .exe
    RM := del /q
    CLEAN_BUILD = powershell -NoProfile -Command "if (Test-Path -LiteralPath 'build') { \
        $$directory = Get-Item -LiteralPath 'build' -Force -ErrorAction Stop; \
        if (!$$directory.PSIsContainer -or $$directory.Parent.FullName -ne (Get-Location).ProviderPath \
            -or ($$directory.Attributes -band [IO.FileAttributes]::ReparsePoint)) { \
            throw 'Expected build to be a directory in the checkout' \
        }; \
        Remove-Item -LiteralPath $$directory.FullName -Recurse -Force -ErrorAction Stop \
    }"
    FIXPATH = $(subst /,\,$1)
    MKDIR_P = if not exist "$(call FIXPATH,$1)" mkdir "$(call FIXPATH,$1)"
    CXXLIBS := -static-libgcc -static-libstdc++ -mconsole
else ifneq ($(filter Darwin,$(HOST_OS_RAW)),)
    $(info OS: macOS)
    OS_NAME := Darwin
    EXE :=
    RM := rm -f
    FIXPATH = $1
    MKDIR_P = mkdir -p $1
    CXXLIBS :=
    AR := ar
else ifneq ($(filter Linux,$(HOST_OS_RAW)),)
    $(info OS: Linux)
    OS_NAME := Linux
    EXE :=
    RM := rm -f
    FIXPATH = $1
    MKDIR_P = mkdir -p $1
    CXXLIBS :=
else
    $(error Unsupported OS: $(HOST_OS_RAW))
endif

ifneq ($(filter x86_64 X86_64 amd64 AMD64 x64 X64,$(HOST_ARCH_RAW)),)
    $(info Architecture: x86-64)
else ifneq ($(filter aarch64 AARCH64 arm64 ARM64 arm64e ARM64E,$(HOST_ARCH_RAW)),)
    $(info Architecture: aarch64)
else
    $(error Unsupported architecture: $(HOST_ARCH_RAW))
endif

CXXFLAGS := -std=gnu++20 -Wall -Wextra -MMD -Isrc/runtime

ifeq ($(OS_NAME),Windows)
    CXXFLAGS += -DNOMINMAX -D_CRT_SECURE_NO_WARNINGS
endif

ifneq ($(RELEASE),0)
    CXXFLAGS += -O3 -DNDEBUG
    CXXLIBS += -s
else ifneq ($(DEBUG),0)
    CXXFLAGS += -g -O0
endif

CXXLIBS += $(CXXLIBS_EXTRA)

# libcurl is used for HTTP/HTTPS on Linux and macOS. pkg-config provides the
# include path for compiling qbx_network.cpp; qbc links the libs at runtime.
ifneq ($(OS_NAME),Windows)
    NETWORK_CFLAGS ?= $(shell pkg-config --cflags libcurl 2>/dev/null)
endif
ifeq ($(OS_NAME),Darwin)
    NETWORK_CFLAGS += -I/usr/local/opt/curl/include -I/opt/homebrew/opt/curl/include
endif

# GTK3 is used for GUI dialogs on Linux. Auto-detect the dev package; if it
# is missing, GUI dialogs compile to no-ops on this build machine.
GTK3_CFLAGS ?=
ifeq ($(OS_NAME),Linux)
    HAVE_GTK3 := $(shell pkg-config --exists gtk+-3.0 && echo yes)
    ifeq ($(HAVE_GTK3),yes)
        GTK3_CFLAGS := $(shell pkg-config --cflags gtk+-3.0 2>/dev/null) -DQBX_GUI_GTK3
    endif
endif

RTL_TARGET := lib/libqbx64.a
RTL_SRC_DIR := src/runtime
RTL_OBJ_DIR := build/runtime
RTL_CPP_SRCS := $(RTL_SRC_DIR)/qbx.cpp $(wildcard $(RTL_SRC_DIR)/*/*.cpp $(RTL_SRC_DIR)/*/*/*.cpp)
RTL_OBJS := $(patsubst $(RTL_SRC_DIR)/%.cpp,$(RTL_OBJ_DIR)/%.o,$(RTL_CPP_SRCS))
ifeq ($(OS_NAME),Darwin)
    RTL_MM_SRCS := $(RTL_SRC_DIR)/clipboard/qbx_clipboard_image_osx.mm \
                   $(RTL_SRC_DIR)/gui/qbx_gui_mac.mm \
                   $(RTL_SRC_DIR)/window/qbx_window_mac.mm
    RTL_OBJS += $(patsubst $(RTL_SRC_DIR)/%.mm,$(RTL_OBJ_DIR)/%.o,$(RTL_MM_SRCS))
endif
RTL_OBJ_DIRS := $(sort $(patsubst %/,%,$(dir $(RTL_OBJS))))

runtime: $(RTL_TARGET)

$(RTL_TARGET): $(RTL_OBJS)
	@$(call MKDIR_P,$(dir $@))
	$(AR) rcs $@ $^

$(RTL_OBJ_DIR)/network/qbx_network.o: CXXFLAGS += $(NETWORK_CFLAGS)
$(RTL_OBJ_DIR)/gui/qbx_gui.o: CXXFLAGS += $(GTK3_CFLAGS)

$(RTL_OBJS): | $(RTL_OBJ_DIRS)

$(RTL_OBJ_DIRS):
	@$(call MKDIR_P,$@)

$(RTL_OBJ_DIR)/%.o: $(RTL_SRC_DIR)/%.mm
	$(CXX) -x objective-c++ $(CXXFLAGS) -c -o $@ $<

$(RTL_OBJ_DIR)/%.o: $(RTL_SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

COMPILER_BIN := qbc$(EXE)
BASIC_FORMATTER ?= ./$(COMPILER_BIN)
COMPILER_BUILD_DIR := build/compiler
COMPILER_DEP := $(COMPILER_BUILD_DIR)/$(basename $(notdir $(COMPILER_BIN))).d
COMPILER_SRCS := src/compiler/qbc.cpp
COMPILER_HDRS := $(wildcard src/compiler/*.hpp)

$(COMPILER_BUILD_DIR):
	@$(call MKDIR_P,$@)

ifeq ($(OS_NAME),Windows)
    WINDRES ?= windres
    WINDRESFLAGS := --include-dir=src/compiler --include-dir=src
    ifneq ($(RELEASE),0)
        WINDRESFLAGS += -DNDEBUG
    endif
    COMPILER_RES := $(COMPILER_BUILD_DIR)/qbc.res.o

$(COMPILER_RES): src/compiler/qbc.rc src/compiler/version.hpp src/qbx64.ico | $(COMPILER_BUILD_DIR)
	$(WINDRES) $(WINDRESFLAGS) -O coff -i $< -o $@
else
    COMPILER_RES :=
endif

compiler: $(COMPILER_BIN)

ifeq ($(wildcard $(COMPILER_DEP)),)
    # Rebuild an existing compiler if its dependency file is missing.
    .PHONY: compiler-deps-missing
    $(COMPILER_BIN): compiler-deps-missing
endif

$(COMPILER_BIN): $(COMPILER_SRCS) $(COMPILER_HDRS) $(COMPILER_RES) | $(COMPILER_BUILD_DIR)
	$(CXX) -MMD $(filter-out -MMD,$(CXXFLAGS)) -MF $(COMPILER_DEP) -MT $@ -o $@ $(COMPILER_SRCS) $(COMPILER_RES) $(CXXLIBS)

TEST_BIN := test_runner$(EXE)
TEST_SRCS := tests/catch2/catch_amalgamated.cpp \
             tests/test_main.cpp \
             tests/test_utils.cpp \
             tests/test_compile.cpp \
             tests/test_qbasic.cpp \
             tests/test_cli_formatter.cpp
TEST_OBJS := $(patsubst %.cpp,%.o,$(TEST_SRCS))

tests/catch2/catch_amalgamated.o: CXXFLAGS += -DCATCH_AMALGAMATED_CUSTOM_MAIN

tests/%.o: tests/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(TEST_BIN): $(COMPILER_BIN) $(RTL_TARGET) $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(TEST_OBJS) $(CXXLIBS)

test_runner: $(TEST_BIN)

test: $(TEST_BIN)
	$(call FIXPATH,./$(TEST_BIN)) $(ARGS)

format: format-cpp format-basic

ifeq ($(OS_NAME),Windows)
format-cpp:
	@powershell -NoProfile -Command "$$cf = Get-Command '$(CLANG_FORMAT)' -ErrorAction SilentlyContinue; if (-not $$cf) { Write-Error 'clang-format not found'; exit 1 }; $$files = Get-ChildItem -Recurse -Path src -Include *.cpp,*.hpp | ForEach-Object { $$_.FullName }; if ($$files) { & $$cf.Source -i --style=file $$files; exit $$LASTEXITCODE }"

format-basic: $(COMPILER_BIN)
	@powershell -NoProfile -Command "$$fmt = '$(BASIC_FORMATTER)'; if (-not (Test-Path $$fmt)) { Write-Error 'BASIC formatter not found'; exit 1 }; Get-ChildItem -Recurse -Path src,inc -Include *.bas,*.bi,*.bm | ForEach-Object { & $$fmt -y $$_.FullName -o $$_.FullName; if ($$LASTEXITCODE -ne 0) { exit $$LASTEXITCODE } }"
else
format-cpp:
	@command -v $(CLANG_FORMAT) >/dev/null 2>&1 || { echo "clang-format not found"; exit 1; }
	@find src -type f \( -name '*.cpp' -o -name '*.hpp' \) -print0 | xargs -0 -r $(CLANG_FORMAT) -i --style=file

format-basic: $(COMPILER_BIN)
	@test -x "$(BASIC_FORMATTER)" || { echo "BASIC formatter not found"; exit 1; }
	@find src inc -type f \( -name '*.bas' -o -name '*.bi' -o -name '*.bm' \) -exec $(BASIC_FORMATTER) -y {} -o {} \;
endif

all: runtime compiler

release: clean
	$(MAKE) RELEASE=1 all

CLEAN_FILES := $(COMPILER_BIN) $(COMPILER_DEP) $(COMPILER_RES) $(RTL_TARGET) $(RTL_OBJS) $(RTL_OBJS:.o=.d) \
    $(TEST_BIN) $(TEST_OBJS) $(TEST_OBJS:.o=.d)
CLEAN_FILES := $(wildcard $(filter-out build/% ./build/% $(abspath build)/%,$(CLEAN_FILES)))

clean:
	@$(CLEAN_BUILD)
ifneq ($(CLEAN_FILES),)
	$(RM) $(call FIXPATH,$(CLEAN_FILES))
endif

-include $(COMPILER_DEP)
-include $(RTL_OBJS:.o=.d)
-include $(TEST_OBJS:.o=.d)

.PHONY: all runtime compiler test test_runner format format-cpp format-basic release clean
