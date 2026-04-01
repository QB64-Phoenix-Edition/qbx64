# QBX64 Compiler
# Copyright (c) 2026 Samuel Gomes

CXX ?= g++
AR ?= ar
CXXFLAGS := -std=gnu++20 -Wall -Wextra -MMD -Ilib/src
LDFLAGS := 

ifeq ($(OS),Windows_NT)
	OS_NAME := Windows
	EXE := .exe
	RM := del /q
	FIXPATH = $(subst /,\,$1)
else
	OS_NAME := $(shell uname -s)
	EXE :=
	RM := rm -f
	FIXPATH = $1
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

RTL_DIR := lib/rtl/$(ARCH_DIR)/$(OS_DIR)
RTL_TARGET := $(RTL_DIR)/libqbx64.a

# Runtime sources
RTL_SRCS := $(wildcard lib/src/*.cpp)
RTL_OBJS := $(RTL_SRCS:.cpp=.o)

COMPILER_BIN := qbx64$(EXE)

all: runtime compiler

runtime: $(RTL_TARGET)

$(RTL_TARGET): $(RTL_OBJS)
	@mkdir -p $(RTL_DIR)
	$(AR) rcs $@ $^

lib/src/%.o: lib/src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

COMPILER_SRCS := src/qbx64.bas $(wildcard src/compiler/*.bi) $(wildcard src/ide/*.bi) $(wildcard src/ide/tui/*.bi)

compiler: $(COMPILER_BIN)

$(COMPILER_BIN): $(COMPILER_SRCS)
	og/qb64pe/qb64pe -x -e -w -q src/qbx64.bas -o $(COMPILER_BIN)

ifeq ($(OS_NAME),Windows)
TEST_CMD := pwsh -NoProfile -ExecutionPolicy Bypass -File ./tests/run_tests.ps1
else
TEST_CMD := ./tests/run_tests.sh
endif

test: compiler
	$(TEST_CMD)

clean:
	-$(RM) $(call FIXPATH,$(COMPILER_BIN))
	-$(RM) $(call FIXPATH,$(RTL_TARGET))
	-$(RM) $(call FIXPATH,$(RTL_OBJS))
	-$(RM) $(call FIXPATH,$(RTL_OBJS:.o=.d))

.PHONY: all runtime compiler test clean
