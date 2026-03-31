# QBX64 Compiler
# Copyright (c) 2026 Samuel Gomes

# Compiler
CXX ?= g++

# Build configuration
BUILD ?= debug

# Common flags
CXXFLAGS := -std=gnu++23 -Wall -Wextra -MMD
LDFLAGS := -static-libgcc -static-libstdc++

# Build types
ifeq ($(BUILD),debug)
    CXXFLAGS += -O0 -g -DDEBUG
else ifeq ($(BUILD),release)
    CXXFLAGS += -O3 -DNDEBUG
    LDFLAGS += -s
endif

# Sources & targets
SRC := source/abc.cpp
TARGET := abc

TEST_SRCS := \
	tests/catch2/catch_amalgamated.cpp \
	tests/test_string.cpp \
	tests/test_tokens.cpp \
	tests/test_preprocessor.cpp \
	tests/test_lexer.cpp \
	tests/test_parser.cpp \
	tests/test_semantic_analyzer.cpp \
	tests/test_code_generator.cpp \
	tests/test_code_generator_advanced.cpp \
	tests/test_linter.cpp \
	tests/test_formatter.cpp \
	tests/test_precedence.cpp \
	tests/test_programs.cpp

TEST_OBJS := $(TEST_SRCS:.cpp=.o)
TEST_TARGET := run_tests

# Sources to format
FORMAT_SRCS := $(wildcard source/*.hpp source/*.cpp tests/*.cpp)

# Platform specifics
ifeq ($(OS),Windows_NT)
	EXE := .exe
	RM := del /q
	FIXPATH = $(subst /,\,$1)
else
	EXE :=
	RM := rm -f
	FIXPATH = $1
endif

# Binaries
BIN = $(TARGET)$(EXE)
TEST_BIN = tests/$(TEST_TARGET)$(EXE)

# Default: debug build and run tests
all: $(BIN) $(TEST_BIN)

# Build the main target
$(BIN): $(SRC)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $<

# Compile each test source to object file
tests/catch2/catch_amalgamated.o: tests/catch2/catch_amalgamated.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<
tests/%.o: tests/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Link test objects to create test binary
$(TEST_BIN): $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^

test: $(TEST_BIN)
	./$(TEST_BIN)

format:
	clang-format -i --style=file $(FORMAT_SRCS)

# Release: clean, optimize and strip build
release: clean
	@$(MAKE) BUILD=release all

# Include auto-generated dependency files
-include $(TEST_OBJS:.o=.d)
-include $(TARGET).d

# Clean up binaries, object, and dependency files
clean:
	-$(RM) \
		$(call FIXPATH,$(BIN)) \
		$(call FIXPATH,$(TEST_BIN)) \
		$(foreach f,$(TEST_OBJS),$(call FIXPATH,$(f))) \
		$(foreach f,$(TEST_OBJS),$(call FIXPATH,$(f:.o=.d))) \
		$(call FIXPATH,$(TARGET).d)

.PHONY: all release clean test format
