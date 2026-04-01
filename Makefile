# QBX64 Compiler
# Copyright (c) 2026 Samuel Gomes

CXX ?= g++
AR  ?= ar
CXXFLAGS_COMMON := -std=gnu++20 -Wall -Wextra -MMD
CXXFLAGS := $(CXXFLAGS_COMMON) -Ilib/src

ifeq ($(OS),Windows_NT)
	OS_NAME  := Windows
	EXE      := .exe
	SOEXT    := dll
	RM       := del /q
	FIXPATH  = $(subst /,\,$1)
else
	OS_NAME  := $(shell uname -s)
	EXE      :=
	RM       := rm -f
	FIXPATH  = $1
	ifeq ($(OS_NAME),Darwin)
		SOEXT  := dylib
	else
		SOEXT  := so
	endif
endif

ifeq ($(OS_NAME),Linux)
	OS_DIR := linux
else ifeq ($(OS_NAME),Darwin)
	OS_DIR := macos
else
	OS_DIR := windows
endif

ARCH_NAME := $(shell uname -m)
ifeq ($(ARCH_NAME),x86_64)
	ARCH_DIR := x86-64
else ifeq ($(ARCH_NAME),amd64)
	ARCH_DIR := x86-64
else ifeq ($(ARCH_NAME),aarch64)
	ARCH_DIR := aarch64
else ifeq ($(ARCH_NAME),arm64)
	ARCH_DIR := aarch64
else
	ARCH_DIR := $(ARCH_NAME)
endif

# ── Runtime (libqbx64.a) ──────────────────────────────────────────────────────

RTL_DIR    := lib/rtl/$(ARCH_DIR)/$(OS_DIR)
RTL_TARGET := $(RTL_DIR)/libqbx64.a
RTL_SRCS   := $(wildcard lib/src/*.cpp)
RTL_OBJS   := $(RTL_SRCS:.cpp=.o)

runtime: $(RTL_TARGET)

$(RTL_TARGET): $(RTL_OBJS)
	@mkdir -p $(RTL_DIR)
	$(AR) rcs $@ $^

lib/src/%.o: lib/src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# ── C++20 compiler (qbc binary) ──────────────────────────────────────────────
#
# The C++20 compiler is entirely in src/compiler/ as a header-only library plus
# a thin main.cpp CLI driver.  No generated tables, no re2c, no yacc/bison.

COMPILER_BIN  := qbc$(EXE)
COMPILER_SRCS := src/compiler/main.cpp
COMPILER_HDRS := $(wildcard src/compiler/*.hpp) src/compiler/qbx64_api.h
COMPILER_CXXFLAGS := $(CXXFLAGS_COMMON) -Isrc/compiler -Ilib/src

IDE_BIN := qbx64$(EXE)

compiler: $(COMPILER_BIN)

$(COMPILER_BIN): $(COMPILER_SRCS) $(COMPILER_HDRS)
	$(CXX) $(COMPILER_CXXFLAGS) -o $@ $(COMPILER_SRCS)

# ── BASIC IDE bootstrap (temporary — removed once C++ compiler reaches parity)
#
# This target builds the BASIC IDE using the OG QB64-PE compiler.
# It will be removed once the C++ compiler can compile src/qbx64.bas itself.

BASIC_IDE_SRCS := src/qbx64.bas \
	$(wildcard src/compiler_basic/*.bi) \
	$(wildcard src/ide/*.bi) \
	$(wildcard src/ide/tui/*.bi)

ide: $(COMPILER_BIN)
	og/qb64pe/qb64pe -x -e -w -q src/qbx64.bas -o $(IDE_BIN)

# ── Tests ─────────────────────────────────────────────────────────────────────

ifeq ($(OS_NAME),Windows)
TEST_CMD := pwsh -NoProfile -ExecutionPolicy Bypass -File ./tests/run_tests.ps1
else
TEST_CMD := ./tests/run_tests.sh
endif

test: compiler
	$(TEST_CMD)

# ── Default targets ───────────────────────────────────────────────────────────

all: runtime compiler ide

# ── Clean ─────────────────────────────────────────────────────────────────────

clean:
	-$(RM) $(call FIXPATH,$(COMPILER_BIN))
	-$(RM) $(call FIXPATH,$(IDE_BIN))
	-$(RM) $(call FIXPATH,$(RTL_TARGET))
	-$(RM) $(call FIXPATH,$(RTL_OBJS))
	-$(RM) $(call FIXPATH,$(RTL_OBJS:.o=.d))

.PHONY: all runtime compiler ide test clean
