# QBX64 - A Modern QB64-PE Rewrite

This repository is a complete, limit-removing, modern rewrite of the QB64-PE compiler and runtime. The goal is to create a professional, high-performance BASIC compiler and IDE using C++20 and Raylib 5.5, while eliminating legacy constraints.

## Project Goals

- **Modern Architecture:** A full rewrite using C++20 and Raylib, replacing legacy C and OpenGL.
- **Limit Removal:** Eliminate historical constraints of BASIC, allowing for larger projects and more complex applications.
- **Cross-Platform:** Full support for Windows, Linux, and macOS.
- **High Performance:** A new compiler and runtime designed for speed, with support for `-O3` and LTO.
- **Clean Codebase:** A modular, namespaced, and well-documented C++ runtime and compiler.

## Current Status

The project is under active development. Key milestones achieved so far:

- **Modern Runtime:** The runtime is now a modular C++20 library, with components for strings, memory, graphics, filesystem, and more.
- **New Code Generator:** The compiler's code generator has been refactored to produce clean, namespaced C++ code.
- **Raylib Integration:** The graphics engine is now based on Raylib, with core drawing primitives (`SCREEN`, `PSET`, `LINE`, `CIRCLE`) implemented.
- **Strict Naming Conventions:** A clear and consistent naming scheme is enforced for both the C++ runtime and the generated BASIC code, ensuring uniqueness and readability.
- **Build System:** The `Makefile` has been modernized to support the new architecture, including optimization flags.

## How to Build

### Prerequisites

- A C++20 compatible compiler (e.g., g++ 10 or later).
- Raylib 5.5 library and headers.
- The original `qb64pe` compiler for bootstrapping.

### Build Commands

- **Build the runtime library:**

  ```bash
  make runtime
  ```

- **Build the compiler:**

  ```bash
  make compiler
  ```

- **Run the tests:**

  ```bash
  make test
  ```

### Compiler Usage

To compile a BASIC file, use the following command:

```bash
./qbx64 -x <your_file.bas>
```

**Compiler Flags:**

- `-f:OptimizeCppProgram=[true|false]`: Enable high-level optimization (`-O3`) and LTO.
- `-f:StripDebugSymbols=[true|false]`: Strip C++ symbols from the executable.
- `-z`: Do not delete the generated C++ source file after compilation.

## Next Steps

The immediate focus is on modernizing `REDIM` and array management to complete the transition away from legacy systems. Following that, the TUI framework will be rewritten to be more responsive and feature-rich.
