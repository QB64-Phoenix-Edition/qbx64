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
- **Integrated IDE Workflows:** IDE syntax checks and build/run actions now call the in-process compiler pipeline instead of shelling out to legacy tools.
- **In-Memory Live Syntax:** The editor's live syntax check no longer writes temporary source files to disk.
- **Project-Root-Aware Paths:** Compiler and preprocessor path resolution now walk parent directories so tests and nested invocations resolve `inc/`, `lib/`, and project-relative includes correctly.
- **Native Formatting Path:** Formatting no longer depends on the OG formatter and uses rewrite-native formatter logic.
- **QB64-Style Logical Lines:** `:` statement separators and trailing `_` line continuation are handled in the lexer/parser for logical-line behavior compatible with QB64-PE guidance.

## Syntax Notes (QB64-PE Aligned)

- `:` can separate multiple executable statements on one source line.
- A trailing `_` before newline continues the logical statement onto the next source line.
- Some constructs (for example metacommands and block terminators such as `END IF`) should remain on their own logical lines as in QB64-PE docs.

## FUNCTION/SUB Extensions

- `FUNCTION` and `SUB` parameter lists support `BYREF` and `BYVAL` markers.
- Parameters support default values (`param = literal_or_const`) and omitted trailing arguments are filled from defaults at call sites.
- `FUNCTION` headers support the extension form `FUNCTION name [(params)] [BYREF] AS type [STATIC]`.
- Function returns support primitive and UDT types via `AS <type>`.
- Legacy typed function names (for example `FUNCTION Name$`) are accepted.
- `EXIT FUNCTION` and `EXIT SUB` are supported in code generation.

### ByRef Safety

- Parameter mode defaults to `BYREF` when neither `BYVAL` nor `BYREF` is specified (QB64-PE compatible).
- `BYREF` arguments must be assignable expressions (variables, indexed values, or members).
- Passing literals or temporary expressions to `BYREF` parameters is rejected at semantic analysis time.
- `BYREF` parameters cannot declare default values.
- Omitted arguments are only valid for parameters with defaults and are not allowed for `BYREF` parameters.
- `FUNCTION ... BYREF AS T` returns a reference-compatible value and can be passed into `BYREF` parameters.
- ByRef-return functions use compiler-managed stable storage for safety, avoiding dangling-reference hazards without requiring user action.

## UDT Notes

- `TYPE ... END TYPE` supports fixed-length array fields, for example `grade(1 TO 10) AS SINGLE`.
- UDT field arrays are generated as fixed-size storage and can be indexed using member indexing syntax (for example `student.grade(0)`).

## _IIF Notes

- `_IIF(condition, whenTrue, whenFalse)` requires exactly 3 arguments.
- `_IIF` evaluates like a ternary value expression (result value, not assignable storage).
- Using a `BYREF`-returning function inside `_IIF` is safe: selected branch value is used and no dangling-reference handling is required by user code.
- `_IIF(...)` itself is not treated as a `BYREF`-assignable argument target.

## Array Notes

- `OPTION BASE 0|1` is parsed and applied to omitted lower bounds in subsequent array declarations.
- `$STATIC` and `$DYNAMIC` control the default array mode used by semantic analysis.
- `DIM STATIC ...` and `DIM SHARED ...` declaration modifiers are parsed and propagated into symbol metadata.
- Arrays declared while `$STATIC` is active are treated as static by default and `REDIM` is rejected for them.
- `$DYNAMIC` restores the default dynamic-array behavior and allows later `REDIM` on arrays declared under that mode.
- Multidimensional array declarations and indexing are supported with flattened storage codegen.
- `LEN(array)` returns the flattened element count.
- `LEN(typeName)` returns the size of a data type in bytes (for example `LEN(_OFFSET)`, `LEN(_MEM)`, `LEN(MyUTD)`).
- `LBOUND(array [, dim])` and `UBOUND(array [, dim])` are supported when bounds are available from declaration metadata.
- `REDIM _PRESERVE` resizes existing arrays while preserving existing leading elements.
- `REDIM _PRESERVE` is constrained to QB-style shape safety: only the upper bound of the last dimension may change.
- `ERASE array1, array2, ...` is parsed, validated, and clears dynamic array storage.

## GOTO, Labels, and Control Flow

- **Labels:** Identifiers followed by a colon (e.g., `loop_start:`) and classic line numbers (e.g., `100 PRINT "hello"` or `100: PRINT "hello"`) are valid jump targets.
- **GOTO:** `GOTO label` transfers execution to the specified label. Labels can be identifiers or numeric line numbers. Example: `GOTO end_program` or `GOTO 1000`.
- **ON...GOTO:** `ON expression GOTO label1, label2, ...` provides multi-way branching based on a numeric expression. The expression value determines which label to jump to (1-indexed). If the value is outside the range, execution continues normally. Example: `ON choice GOTO opt1, opt2, opt3`.
- **IF...GOTO:** Ancient QB64-PE syntax: `IF condition GOTO label` is equivalent to `IF condition THEN GOTO label` and is parsed and supported.
- **QB64-PE Jump Rules Enforced:** Undefined jump targets are rejected (`Label 'X' not defined`), duplicate labels in the same program unit are rejected (`Duplicate label (...)`), and labels are routine-local (a `GOTO` in main cannot target a label inside a `SUB`/`FUNCTION`).

## PRINT Shorthand (`?`)

- QB64-PE/GW-BASIC shorthand `?` is supported as an alias for `PRINT`.
- Example: `? "Hello"` is parsed exactly like `PRINT "Hello"`.

## C++ Name Mangling

The compiler uses a consistent naming scheme for all generated C++ identifiers to ensure uniqueness and avoid symbol collisions. This is critical because BASIC allows constructs like `i%`, `i&`, and `i$` in the same scope, which cannot coexist in C++.

**Mangling Scheme:**

- **Variables:** `VAR_<TYPE>_<NAME>` — Type prefix includes C++ type information (e.g., `INT32`, `FLOAT64`, `STRING`). Example: `VAR_INT32_X`, `VAR_STRING_NAME`, `VAR_ARRAY_DATA`.
- **Functions:** `FUNC_<NAME>` — Function names are prefixed with `FUNC_`. Example: `FUNC_DOSOMETHING`, `FUNC_CALCULATE`.
- **Subroutines:** `SUB_<NAME>` — Subroutine names are prefixed with `SUB_`. Example: `SUB_SETUP`, `SUB_CLEANUP`.
- **Types:** `TYPE_<NAME>` — User-defined types are prefixed with `TYPE_`. Example: `TYPE_STUDENT`, `TYPE_POINT`.
- **Labels:** `LABEL_<NAME>` — Labels are prefixed with `LABEL_` for goto/label statements. Example: `LABEL_START`, `LABEL_ERROR_HANDLER`.

All mangled names use uppercase alphanumeric characters and underscores, with non-alphanumeric characters from the original BASIC name stripped. This ensures compatibility with C++ identifier rules and prevents name collisions across different symbol categories.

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
./qbc -x <your_file.bas>
```

**Compiler Flags:**

- `-o3`: Enable high-level optimization (`-O3`) and LTO for generated C++ compilation.
- `-z`: Do not delete the generated C++ source file after compilation.
- `-f:*`: Legacy compatibility form accepted by the CLI for test harness compatibility.
- `-f:FORMAT=<on|off>`: Overrides formatter policy for `ShouldFormat`-driven paths.

## Next Steps

1. Complete remaining dynamic-array parity details (`$STATIC/$DYNAMIC`, full `_PRESERVE` shape rules, runtime-compatible bound metadata updates).
2. Continue replacing legacy TUI toolbox modules under `src/ide/tui/` with rewrite-native modules that support resize-aware layouts.
3. Expand compile and QBasic smoke coverage for rewrite-only behaviors and keep the shell harness aligned with the rewrite compiler's optional debug artifacts.
4. Keep generated C++ naming and source placement behavior aligned with the rewrite architecture (`random.cpp` near source input).
