# Makefile for QBASIC compiler
# Cross-platform: Linux, macOS (Darwin), and Windows (MSYS/MinGW)
# Components: libqb (C++20 runtime) and compiler

# Detect OS and set paths accordingly
ifeq ($(OS),Windows_NT)
    DETECTED_OS := Windows
    EXE_EXT := .exe
    SHELL := cmd.exe
    .SHELLFLAGS := /c
else
    DETECTED_OS := $(shell uname -s)
    EXE_EXT :=
endif

AR := llvm-ar rcs

# Build configuration
DEBUG ?= 0

# Project targets
LIB_QB := libqb.a
TARGET_QBC := qbc$(EXE_EXT)
TARGET_TESTS := test_runner$(EXE_EXT)

# Directories
BUILD_DIR := build

# Select the bundled raylib archive matching the host architecture.
ifeq ($(DETECTED_OS),Windows)
    HOST_ARCH := $(PROCESSOR_ARCHITECTURE)
else
    HOST_ARCH := $(shell uname -m)
endif

ifneq ($(filter AMD64 x86_64,$(HOST_ARCH)),)
    RAYLIB_ARCH := x86-64
else ifneq ($(filter ARM64 arm64 aarch64,$(HOST_ARCH)),)
    RAYLIB_ARCH := aarch64
else
    $(error Unsupported host architecture '$(HOST_ARCH)')
endif

# Compiler and Library directories
QB_SRC := source
COMPILER_SRC := source/compiler

# Executable directories
TESTS_SRC := tests

# libqb source files (C++20 library)
QB_SOURCES := $(wildcard $(QB_SRC)/libqb/*.cc)
QB_OBJECTS := $(patsubst $(QB_SRC)/libqb/%.cc,$(BUILD_DIR)/qb/%.o,$(QB_SOURCES))

# qbc source files (links libqb + compiler directly)
COMPILER_SOURCES := $(wildcard $(COMPILER_SRC)/*.cc)
COMPILER_OBJECTS := $(patsubst $(COMPILER_SRC)/%.cc,$(BUILD_DIR)/compiler/%.o,$(COMPILER_SOURCES))

# test-specific compiler objects (needed by test_runner) - exclude qbc.cc and compiler.cc
TEST_COMPILER_OBJECTS := $(filter-out $(BUILD_DIR)/compiler/qbc.o $(BUILD_DIR)/compiler/compiler.o,$(COMPILER_OBJECTS))

# tests source files (C++ executable)
TESTS_SOURCES := $(wildcard $(TESTS_SRC)/unit/*.cpp)
TESTS_OBJECTS := $(patsubst $(TESTS_SRC)/unit/%.cpp,$(BUILD_DIR)/tests/unit/%.o,$(TESTS_SOURCES))

# Compilers
CXX := clang++

# Compiler flags
CXXFLAGS := -Wall -Wextra -std=gnu++20

# Debug vs Release configuration
ifeq ($(DEBUG),1)
    CXXFLAGS += -g -O0 -DDEBUG
else
    CXXFLAGS += -O2 -DNDEBUG
endif

# raylib 6 static library path
ifeq ($(DETECTED_OS),Windows)
    RAYLIB_PLATFORM := windows
else ifeq ($(DETECTED_OS),Darwin)
    RAYLIB_PLATFORM := macos
else
    RAYLIB_PLATFORM := linux
endif

# Catch2 amalgamated (local)
CATCH2_SOURCES := $(wildcard tests/catch2/*.cpp)
CATCH2_OBJECTS := $(patsubst tests/catch2/%.cpp,$(BUILD_DIR)/tests/catch2/%.o,$(CATCH2_SOURCES))

# Linker flags
LDFLAGS := source/libqb/raylib/lib/$(RAYLIB_ARCH)/$(RAYLIB_PLATFORM)/libraylib.a -lm

# Platform-specific settings
ifeq ($(DETECTED_OS),Windows)
    CFLAGS += -D_WIN32
    CXXFLAGS += -D_WIN32
    LDFLAGS += -mconsole -lopengl32 -lgdi32 -lwinmm
else ifeq ($(DETECTED_OS),Darwin)
    LDFLAGS += -framework CoreFoundation -framework Cocoa -framework IOKit -framework Metal
else
    LDFLAGS += -ldl -lpthread -lX11 -lGL
endif

QBC_LDFLAGS := $(LDFLAGS)

# Default target - build all libraries and executables
all: create-dirs $(LIB_QB) $(TARGET_QBC) $(TARGET_TESTS)

# Build library only
libs: create-dirs $(LIB_QB)

# Build executables only
executables: create-dirs $(TARGET_QBC) $(TARGET_TESTS)

# Create build directories
ifeq ($(DETECTED_OS),Windows)
create-dirs:
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
	@if not exist "$(BUILD_DIR)/qb" mkdir "$(BUILD_DIR)/qb"
	@if not exist "$(BUILD_DIR)/compiler" mkdir "$(BUILD_DIR)/compiler"
	@if not exist "$(BUILD_DIR)/tests" mkdir "$(BUILD_DIR)/tests"
	@if not exist "$(BUILD_DIR)/tests/catch2" mkdir "$(BUILD_DIR)/tests/catch2"
	@if not exist "$(BUILD_DIR)/tests/unit" mkdir "$(BUILD_DIR)/tests/unit"
else
create-dirs:
	@mkdir -p $(BUILD_DIR)/qb $(BUILD_DIR)/compiler \
		$(BUILD_DIR)/tests/catch2 $(BUILD_DIR)/tests/unit
endif

# Compile C++ source files for libqb
$(BUILD_DIR)/qb/%.o: $(QB_SRC)/libqb/%.cc | create-dirs
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Build libqb.a (C++ static library)
$(LIB_QB): $(QB_OBJECTS)
	@echo "Archiving libqb.a"
	$(AR) $@ $^
	@echo "Build complete: $@"

# Build qbc executable (links libqb + compiler sources directly)
$(TARGET_QBC): $(COMPILER_OBJECTS) $(LIB_QB)
	@echo "Linking qbc"
	$(CXX) $(COMPILER_OBJECTS) $(LIB_QB) $(QBC_LDFLAGS) -o $@
	@echo "Build complete: $@"

# Build tests executable (links with libqb + compiler sources)
$(TARGET_TESTS): $(TESTS_OBJECTS) $(BUILD_DIR)/tests/catch2/catch_amalgamated.o $(LIB_QB) $(TEST_COMPILER_OBJECTS)
	@echo "Linking tests"
	$(CXX) $(TESTS_OBJECTS) $(BUILD_DIR)/tests/catch2/catch_amalgamated.o $(LIB_QB) $(TEST_COMPILER_OBJECTS) $(LDFLAGS) -o $@
	@echo "Build complete: $@"

# Compile C++ source files for compiler
$(BUILD_DIR)/compiler/%.o: $(COMPILER_SRC)/%.cc | create-dirs
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compile C++ source files for tests
$(BUILD_DIR)/tests/catch2/%.o: $(TESTS_SRC)/catch2/%.cpp | create-dirs
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/unit/%.o: $(TESTS_SRC)/unit/%.cpp | create-dirs
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean build artifacts
ifeq ($(DETECTED_OS),Windows)
clean:
	@echo "Cleaning build artifacts"
	@if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
	@if exist "$(LIB_QB)" del /f /q "$(LIB_QB)"
	@if exist "$(TARGET_QBC)" del /f /q "$(TARGET_QBC)"
	@if exist "$(TARGET_TESTS)" del /f /q "$(TARGET_TESTS)"
	@echo "Clean complete"

# Clean specific targets
clean-libs:
	@echo "Cleaning libraries only"
	@if exist "$(LIB_QB)" del /f /q "$(LIB_QB)"
	@echo "Library clean complete"

clean-exe:
	@echo "Cleaning executables only"
	@if exist "$(TARGET_QBC)" del /f /q "$(TARGET_QBC)"
	@if exist "$(TARGET_TESTS)" del /f /q "$(TARGET_TESTS)"
	@echo "Executable clean complete"
else
clean:
	@echo "Cleaning build artifacts"
	rm -rf $(BUILD_DIR)
	rm -f $(LIB_QB) $(TARGET_QBC) $(TARGET_TESTS)
	@echo "Clean complete"

clean-libs:
	@echo "Cleaning libraries only"
	rm -f $(LIB_QB)
	@echo "Library clean complete"

clean-exe:
	@echo "Cleaning executables only"
	rm -f $(TARGET_QBC) $(TARGET_TESTS)
	@echo "Executable clean complete"
endif

# Help target
show-help:
	@echo "QBASIC Compiler - Makefile"
	@echo ""
	@echo "Build Configuration:"
	@echo "  DEBUG=0/1        - Enable debug build (default: 0)"
	@echo ""
	@echo "Targets:"
	@echo "  all              - Build all libraries and executables (default)"
	@echo "  libs             - Build libqb.a library"
	@echo "  executables      - Build all executables (qbc, tests)"
	@echo "  test             - Build and run the test suite"
	@echo "  clean            - Remove all build artifacts"
	@echo "  clean-libs       - Remove libqb.a only"
	@echo "  clean-exe        - Remove executables only"
	@echo "  show-help        - Show this help message"
	@echo ""
	@echo "Usage Examples:"
	@echo "  make                      - Build all (release)"
	@echo "  make DEBUG=1              - Build all (debug)"
	@echo "  make libs                 - Build libqb.a only"
	@echo "  make executables          - Build executables only"
	@echo "  make test                 - Build and run tests"
	@echo "  make clean                - Clean all build files"
	@echo ""
	@echo "Architecture:"
	@echo "  libqb.a           - C++ runtime library (graphics, sound, runtime)"
	@echo "  qbc               - Compiler executable (links libqb + compiler sources)"
	@echo "  test_runner       - Test executable (links libqb + compiler sources)"

# Run tests
test: $(TARGET_TESTS)
	@echo "Running test suite..."
ifeq ($(DETECTED_OS),Windows)
	.\$(TARGET_TESTS)
else
	./$(TARGET_TESTS)
endif

.PHONY: all libs executables test clean clean-libs clean-exe show-help create-dirs

ifeq ($(DETECTED_OS),Windows)
.PHONY: qbc test_runner
qbc: $(TARGET_QBC)
test_runner: $(TARGET_TESTS)
endif
