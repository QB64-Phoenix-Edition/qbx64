# QBX64 Compiler & IDE
# Copyright (c) 2026 Samuel Gomes

CXX ?= c++
CC ?= cc
AR ?= ar
CLANG_FORMAT ?= clang-format
RELEASE ?= 0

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
$(info OS: Windows)
OS_NAME := Windows
OS_DIR := windows
EXE := .exe
RM := del /q
FIXPATH = $(subst /,\,$1)
MKDIR_P = if not exist "$(call FIXPATH,$1)" mkdir "$(call FIXPATH,$1)"
CXXLIBS := -static-libgcc -static-libstdc++ -mconsole
else ifneq ($(filter Darwin,$(HOST_OS_RAW)),)
$(info OS: macOS)
OS_NAME := Darwin
OS_DIR := macos
EXE :=
RM := rm -f
FIXPATH = $1
MKDIR_P = mkdir -p $1
CXXLIBS :=
else ifneq ($(filter Linux,$(HOST_OS_RAW)),)
$(info OS: Linux)
OS_NAME := Linux
OS_DIR := linux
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
ARCH_DIR := x86-64
else ifneq ($(filter aarch64 AARCH64 arm64 ARM64 arm64e ARM64E,$(HOST_ARCH_RAW)),)
$(info Architecture: aarch64)
ARCH_DIR := aarch64
else
$(error Unsupported architecture: $(HOST_ARCH_RAW))
endif

CXXFLAGS := -std=gnu++20 -Wall -Wextra -MMD

ifneq ($(RELEASE),0)
CXXFLAGS += -O3 -DNDEBUG
CXXLIBS += -s
endif

CXXLIBS += $(CXXLIBS_EXTRA)

# OpenSSL is required by cpp-httplib's HTTPS support. pkg-config provides the
# include path for compiling qbx_network.cpp; qbc links the libs at runtime.
OPENSSL_CFLAGS ?= $(shell pkg-config --cflags openssl 2>/dev/null)
ifeq ($(OS_NAME),Darwin)
    OPENSSL_CFLAGS += -I/usr/local/opt/openssl/include -I/opt/homebrew/opt/openssl/include
endif

RTL_DIR := lib/rtl/$(ARCH_DIR)/$(OS_DIR)
RTL_TARGET := $(RTL_DIR)/libqbx64.a
RTL_SRCS := $(wildcard lib/src/*.cpp)

# clip clipboard library (MIT, from David Capello)
CLIP_SRCS := lib/src/clip/clip.cpp lib/src/clip/image.cpp
ifeq ($(OS_NAME),Linux)
    CLIP_SRCS += lib/src/clip/clip_x11.cpp
    CLIP_CFLAGS := -DCLIP_ENABLE_IMAGE=1 -DHAVE_PNG_H=1 $(shell pkg-config --cflags xcb libpng 2>/dev/null)
else ifeq ($(OS_NAME),Darwin)
    CLIP_SRCS += lib/src/clip/clip_osx.mm
    CLIP_CFLAGS := -DCLIP_ENABLE_IMAGE=1 -DHAVE_PNG_H=1
else ifeq ($(OS_NAME),Windows)
    CLIP_SRCS += lib/src/clip/clip_win.cpp lib/src/clip/clip_win_bmp.cpp lib/src/clip/clip_win_wic.cpp
    CLIP_CFLAGS := -DCLIP_ENABLE_IMAGE=1
endif
RTL_SRCS += $(CLIP_SRCS)
RTL_OBJS := $(patsubst %.cpp,%.o,$(patsubst %.mm,%.o,$(RTL_SRCS)))

TINYFD_DIR := lib/external/tinyfiledialogs
TINYFD_LIB_DIR := $(TINYFD_DIR)/lib/$(ARCH_DIR)/$(OS_DIR)
TINYFD_TARGET := $(TINYFD_LIB_DIR)/libtinyfiledialogs.a
TINYFD_SRC := $(TINYFD_DIR)/tinyfiledialogs.c
TINYFD_OBJ := $(TINYFD_DIR)/tinyfiledialogs.o

runtime: $(RTL_TARGET) $(TINYFD_TARGET)

$(RTL_TARGET): $(RTL_OBJS)
	@$(call MKDIR_P,$(RTL_DIR))
	$(AR) rcs $@ $^

$(TINYFD_TARGET): $(TINYFD_OBJ)
	@$(call MKDIR_P,$(TINYFD_LIB_DIR))
	$(AR) rcs $@ $^

lib/src/qbx_network.o: CXXFLAGS += $(OPENSSL_CFLAGS)
lib/src/qbx_clipboard.o: CXXFLAGS += $(CLIP_CFLAGS)

lib/src/clip/%.o: lib/src/clip/%.cpp
	$(CXX) $(CXXFLAGS) $(CLIP_CFLAGS) -c -o $@ $<

lib/src/clip/%.o: lib/src/clip/%.mm
	$(CXX) -x objective-c++ $(CXXFLAGS) $(CLIP_CFLAGS) -c -o $@ $<

lib/src/%.o: lib/src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(TINYFD_OBJ): $(TINYFD_SRC)
	$(CC) -c -o $@ $<

COMPILER_BIN := qbc$(EXE)
BASIC_FORMATTER ?= ./$(COMPILER_BIN)
COMPILER_DEP := $(basename $(COMPILER_BIN)).d
COMPILER_SRCS := src/qbc.cpp
COMPILER_HDRS := $(wildcard src/compiler/*.hpp)

compiler: $(COMPILER_BIN)

$(COMPILER_BIN): $(COMPILER_SRCS) $(COMPILER_HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(COMPILER_SRCS) $(CXXLIBS)

IDE_BIN := qbx64$(EXE)
IDE_FLAGS := -x -e -w

ifneq ($(RELEASE),0)
IDE_FLAGS += -f:OptimizeCppProgram=true
endif

ide: $(COMPILER_BIN) $(RTL_TARGET)
	./$(COMPILER_BIN) $(IDE_FLAGS) src/qbx64.bas -o $(IDE_BIN)

ifeq ($(OS_NAME),Windows)
TEST_CMD := pwsh -NoProfile -ExecutionPolicy Bypass -File ./tests/run_tests.ps1
else
TEST_CMD := ./tests/run_tests.sh
endif

test: compiler runtime
	$(TEST_CMD)

format: format-cpp format-basic

format-cpp:
	@command -v $(CLANG_FORMAT) >/dev/null 2>&1 || { echo "clang-format not found"; exit 1; }
	@find src lib/src -type f \( -name '*.cpp' -o -name '*.hpp' \) -print0 | xargs -0 -r $(CLANG_FORMAT) -i --style=file

format-basic: $(COMPILER_BIN)
	@test -x "$(BASIC_FORMATTER)" || { echo "BASIC formatter not found"; exit 1; }
	@find src inc -type f \( -name '*.bas' -o -name '*.bi' -o -name '*.bm' \) -exec $(BASIC_FORMATTER) -y {} -o {} \;

all: runtime compiler ide

release: clean
	$(MAKE) RELEASE=1 all

clean:
	-$(RM) $(call FIXPATH,$(COMPILER_BIN))
	-$(RM) $(call FIXPATH,$(COMPILER_DEP))
	-$(RM) $(call FIXPATH,$(IDE_BIN))
	-$(RM) $(call FIXPATH,$(RTL_TARGET))
	-$(RM) $(call FIXPATH,$(RTL_OBJS))
	-$(RM) $(call FIXPATH,$(RTL_OBJS:.o=.d))
	-$(RM) $(call FIXPATH,$(TINYFD_TARGET))
	-$(RM) $(call FIXPATH,$(TINYFD_OBJ))

-include $(COMPILER_DEP)
-include $(RTL_OBJS:.o=.d)

.PHONY: all runtime compiler ide test format format-cpp format-basic release clean
