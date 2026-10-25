---
name: format-code
description: Format C++ and BASIC source code using clang-format and qbc pretty-printer
---

# Code Formatting Guide

Use this skill to format C++ headers/sources and BASIC source/include files across the QBX64 repository according to project standards.

## Formatting Commands

Format all repository code (both C++ and BASIC):
```bash
make format
```

### C++ Code Formatting Only

Formats all `.cpp` and `.hpp` files under `src/` and `lib/src/` using `clang-format` and the project `.clang-format` configuration:
```bash
make format-cpp
```

*Note on Windows / PowerShell:* If running in environments where POSIX `find` and `xargs` are not present, format modified files individually:
```bash
clang-format -i --style=file path/to/file.cpp path/to/file.hpp
```

### BASIC Code Formatting Only

Pretty-prints all `.bas`, `.bi`, and `.bm` files under `src/` and `inc/` using the `qbc` compiler's built-in pretty-printer (`-y` switch):
```bash
make format-basic
```

*Formatting individual BASIC files:*
```bash
./qbc -y file.bas -o file.bas
```

## Formatting Standards

1. **C++**:
   - Strictly conforms to `.clang-format` in the repository root.
   - Flush-left emission for generated C++ (`code_generator.hpp`).
   - Standard 4-space indentation, no tabs.
2. **BASIC**:
   - Capitalized keywords and statements.
   - 4-space indentation for structured blocks (`IF...END IF`, `SELECT...END SELECT`, `SUB...END SUB`, etc.).
   - Explicit procedure qualifiers where appropriate.
