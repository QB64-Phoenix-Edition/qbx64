# QBX64 Compiler & IDE Rewrite Instructions

## Project Overview

This is a **major shift** to a complete, limit-removing, modern rewrite of both the **compiler** and the **runtime** for QB64-PE. We are no longer retrofitting the rewrite compiler into the gold runtime. We have complete freedom to implement both the way we want without being limited by legacy constraints.

The project is structured to eventually separate the compiler and IDE, but for now they remain integrated. The code must be professional, modular, and maintainable.

## Repository Structure

- `og/` — The "original" legacy compilers for reference and bootstrapping.
  - `og/qb64-sdl/` — The old SDL-based QB64.
  - `og/qb64/` — The last "official" QB64 compiler.
  - `og/qb64pe/` — The latest QB64-PE compiler. We use its binary (`og/qb64pe/qb64pe` or `og/qb64pe/qb64pe.exe`) to **bootstrap** our rewrite compiler.
- `inc/` — QBX64 BASIC header (.bi) files.
  - `inc/internal/` — Internal auto-included files.
- `lib/` — Third-party libraries and our C++ runtime.
  - `lib/raylib/include/` — Raylib 5.5 headers.
  - `lib/raylib/lib/<arch>/<os>/` — Raylib static libraries (Linux, macOS, Windows across x86-64 and aarch64).
  - `lib/src/` — Our rewritten C++20 runtime source files (`.cpp`, `.hpp`).
  - `lib/rtl/<arch>/<os>/` — Where our compiled runtime library (`libqbx64.a`) is generated.
- `src/` — The rewrite compiler and IDE BASIC sources.
  - `src/qbx64.bas` — The main entry point for the compiler/IDE.
  - `src/compiler/` — Compiler modules (`.bi` files).
  - `src/ide/` — IDE modules (`.bi` files).
  - `src/ide/tui/` — TUI framework (currently based on Microsoft PDS Toolbox sources, but must be rewritten to adapt to our coding style, adapt to window resizes, and drop obsolete B&W modes).
- `tests/` — Test suite and expected behavior. We should remove the legacy license, format, c, converter, and dist tests. Just keep compile_tests and qbasic_testcases. Add any additional test to compile_tests (especially for the new features the rewrite supports). 

## Tools and External Help

- **QB64-PE MCP:** Use the `qb64pe` MCP tools whenever you need to look up QB64-PE keywords, wiki documentation, or best practices. This is your primary source of truth for language behavior.
- **OG Compiler as Oracle:** When the correct language behavior is unclear, you may run test programs with `og/qb64pe/qb64pe -x -w` to observe gold behavior directly. You may also read source code under `og/` to understand how the gold compiler implements something. All we need to do is follow the guidelines here — implement the rewrite cleanly rather than copying legacy code.

## Coding Constraints & Guidelines

- **No Shell Commands:** Avoid using shell commands (e.g., `system()`, `popen()`, `uname`) in the runtime or compiler. Use **Raylib** or **Standard C/C++ libraries** instead.
- **No `ON ERROR` in Compiler/IDE Code:** Do not use `ON ERROR GOTO`, `ON ERROR RESUME NEXT`, or any `ON ERROR` variant anywhere in the compiler (`src/compiler/`) or IDE (`src/ide/`) source. These constructs are supported as a *language feature* users can write in their BASIC programs, but our own internal tooling must use structured, explicit checks (e.g., `_FILEEXISTS`, `_DIREXISTS`) instead of error trapping.
- **OS-Specific Code:** If a feature is unavailable in Raylib or the standard library, you may write OS-specific implementations. However, you **must** provide implementations for **Windows, Linux, and macOS**.
  - Use the `$IF` metacommand with the following precompiler variables:
    - `$IF MACOSX` — Check for macOS **first** (both `LINUX` and `MACOSX` are defined on macOS in the legacy compiler, so order matters).
    - `$IF LINUX` — Check for Linux (but only after macOS check).
    - `$IF WINDOWS` — Check for Windows.
  - Example:
    ```basic
    $IF MACOSX THEN
        ' macOS-specific code here
    $ELSEIF LINUX THEN
        ' Linux-specific code here
    $ELSEIF WINDOWS THEN
        ' Windows-specific code here
    $END IF
    ```
- **Logging:** Use Raylib's built-in logging functions (e.g., `TraceLog`) instead of custom logging implementations where applicable.
- **C++ Namespacing & Types:**
  - **Never use the `using` keyword** (e.g., `using namespace std;` or `using qbx64::int32_t;`). Always use **fully qualified names** (e.g., `std::cout`, `qbx64::String`).
  - **Standard Types Only:** Do not use custom type aliases like `Int32` or `Byte`. Use the standard types from `<cstdint>` directly (e.g., `int32_t`, `uint8_t`, `int64_t`).
- **Naming Conventions:** Strictly follow the project naming conventions defined below in all new and refactored code.

## Build and Test Commands

### Build

We use the root `Makefile` to build both the runtime and bootstrap the compiler.

- Build the C++20 runtime (`libqbx64.a`):
  ```sh
  make runtime
  ```
- Bootstrap the rewrite compiler (`qbx64`):
  ```sh
  make compiler
  ```
- Build both:
  ```sh
  make all
  ```

### Tests

- Run the full test suite using the newly built `qbx64`:
  ```sh
  make test
  ```
- For focused smoke checks while iterating, prefer:
  ```sh
  ./tests/assert.sh ./tests/compile_tests.sh ./qbx64 <category>
  ```
- Do not assume `internal/temp/compilelog.txt` is always emitted by the rewrite compiler. Test scripts must gracefully handle missing compile logs.

## Runtime Architecture (C++20 & Raylib)

- The new runtime is written in **C++20** (gnu++20).
- It is built on top of **Raylib 5.5**.
- Source files (`.cpp`, `.hpp`) belong in `lib/src/` and should be grouped logically with appropriate names.
- Compiling the runtime generates `lib/rtl/<arch>/<os>/libqbx64.a`.
- The generated C++ output from our BASIC compiler will be linked directly against `libqbx64.a` and `libraylib.a`. This delegates dependency management to the linker, abandoning the legacy gold compiler's pre-processor define approach.
- Support **Optional Arguments** using modern C++ features (like overloaded functions or `std::optional`) rather than the legacy bit-mask approach.

## Compiler Architecture

- The compiler is written in BASIC and starts at `src/qbx64.bas`.
- Output generation: Instead of outputting to `internal/temp`, the compiler should generate a `.cpp` file with a **random unique name** at the **same location** as the input `.bas` source file. It then compiles that `.cpp` file using the C++ compiler.
- Once we have 100% confidence in our code, the `og/` directory will be deleted, and CI workflows will dynamically download the latest QB64-PE to bootstrap our compiler.
- You are free to "cheat" and study code from any compiler in `og/`, but you must write clean, professional code instead of copying spaghetti code.

## IDE and TUI Architecture

- The IDE remains integrated in `src/qbx64.bas` for now but uses components from `src/ide/`.
- The TUI currently has legacy Microsoft PDS Toolbox files in `src/ide/tui/`. These must be **rewritten** to match our project's naming conventions and coding style.
- The new TUI must adapt to window resizes and should disregard obsolete constraints like black-and-white modes. Reference `UIDemo.bas` to understand the goal.

## Key Conventions

- **BASIC Sources:** Use pseudo-namespaces. Each namespace must live in one `.bi` file. Use `snake_case.bi` filenames. Guard all `.bi` files with `$INCLUDEONCE`.
- **C++ Sources:** Must use C++20. Use modern, clean C++ paradigms.
- **BASIC Naming:** 
  - `Namespace_VerbNoun` / `Namespace_TypeName` for exported members.
  - `__Namespace_Internal` for private globals.
  - `lowerCamelCase` for local variables.
- **C++ Naming:**
  - **Types**: `CamelCase` (e.g., `CodeGenerator`, `ASTNode`).
  - **Functions**: `CamelCase` (e.g., `ProcessFile()`, `Match()`).
  - **Variables**: `camelCase` (e.g., `current`, `tok`).
  - **Constants**: `CamelCase` for static/global constants (e.g., `MaxDepth`), and `UPPER_SNAKE_CASE` for macros (e.g., `DEBUG_LOG`).
  - **Filenames**: Match primary class/struct in `snake_case` (e.g., `semantic_analyzer.hpp`, `test_lexer.cpp`).
- **Generated Code Naming (Critical for BASIC uniqueness):**
  - **Functions**: Prefix with `FUNC_` (e.g., `FUNC_MyFunction`).
  - **Subroutines**: Prefix with `SUB_` (e.g., `SUB_MySub`).
  - **Types/Structs**: Prefix with `TYPE_` (e.g., `TYPE_MyStruct`).
  - **Variables**: Prefix with `VAR_<TYPE>_` where TYPE is the standard C++ type (e.g., `VAR_INT32_i`, `VAR_STRING_myStr`, `VAR_FLOAT64_result`). This is essential because BASIC allows `i%`, `i&`, `i$` to be unique in the same scope.
- Arrays must declare both bounds explicitly.
- **Never use type symbols** (`%`, `%%`, `&`, `!`, `#`) except in function names where `AS TYPE` isn't supported.
- **Boolean Logic:** Prefer `_ANDALSO` and `_ORELSE` for short-circuiting.
- **Paths:** Resolve project-relative files against `_STARTDIR$`. If the process starts in a nested directory (for example while tests `cd` into subfolders), walk parent directories to locate the project root before composing `lib/`, `inc/`, and `tests/` paths.

## Language Features & QB64-PE Semantics

- **DIM vs REDIM**:
  - `DIM` declares variables with optional initializers (e.g., `DIM x = 42`, `DIM arr(10) = {1,2,3,...}`).
  - `REDIM` redimensions **existing dynamic arrays only**. It does NOT support initializers; attempting `REDIM x = value` is a syntax error.
  - Parser will reject `REDIM` statements with initializers and report error: "REDIM does not support initializers".
- **Arrays**: Must declare bounds explicitly in both DIM and REDIM (e.g., `DIM arr(1 TO 10)`, `REDIM arr(1 TO 20)`).
- Consult the **QB64-PE MCP** tools (keyword lookup, wiki search) for definitive language semantics when in doubt.

## Allowed Modifications

- You may modify code inside `src/`, `lib/src/`, `inc/`, `tests/`, `.github/` and the root including `Makefile`.
- You should update `.github/copilot-instructions.md` when the architecture or workflow changes.
- Do not modify files in `og/` unless explicitly requested.

## Active TODOs

Track these known issues and fix them in priority order. Remove entries as they are resolved.

### Compiler / Runtime (`src/`, `lib/src/`) — MEDIUM
1. **Implement remaining runtime helper functions**: Some builtins and utility functions still need C++ implementations (e.g., `func__base64decode`, `func__base64encode`, `func__inflate`, `func__deflate`, `funcscompare`, etc.)
2. **Fix string/type conversion issues**: Address runtime type conversion errors in generated code (e.g., string indexing with `[]`, `ucd` variable handling).

## Recently Completed (Latest Session)

 ✅ **Runtime Helper Functions (Batch 1)**: Implemented `array_check()` for array bounds validation, and `print_using*()` family for PRINT USING string formatting in `lib/src/qbx_console.cpp` and `qbx_legacy.hpp`.
 ✅ **Error Handling Alias**: Added `#define new_error var_int32_new_error` for generated code compatibility.
 ✅ **String Functions (Batch 2)**: Implemented `String::InStr()` methods for substring searching, and `func_spc()` wrapper for SPC() builtin.
 ✅ **Codegen Fix for InStr**: Removed legacy 4th parameter (bitmask padding) from INSTR codegen to match modern function signature.
 ✅ **Legacy Test Cleanup**: Removed `tests/compile_tests/qb64pe/` and legacy categories `license`, `format`, `c`, `converter`, `dist`.
 ✅ **TUI Module Rewrite**: Replaced legacy Microsoft PDS toolbox modules in `src/ide/tui/General.bi`, `src/ide/tui/Menu.bi`, `src/ide/tui/Mouse.bi`, and `src/ide/tui/Window.bi` with modernized, lightweight modules and compatibility wrappers.
 ✅ **Compiler Fixes**: Previously completed optional argument codegen fix (removed legacy bitmask padding scheme) and GOSUB codegen fixes.
 ✅ **IDE In-Process Workflows**: IDE syntax checks and build actions now use compiler entry points directly instead of shelling out to the executable.
 ✅ **In-Memory Live Syntax Checks**: `IDEBack_LiveSyntaxCheck` no longer writes temporary source files to disk.
 ✅ **Project Root Resolution**: CLI, preprocessor, and parser now walk parent directories from `_STARTDIR$` when resolving project-relative files and debug outputs.
 ✅ **Test Harness Refresh**: Shell tests now resolve repo-root-relative compiler/result paths and tolerate missing `compilelog.txt` artifacts.
- This is a long-term iterative rewrite.
- Gold behavior is authoritative; gold implementation quality is not.
