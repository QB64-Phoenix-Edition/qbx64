# QBX64 Design

QBX64 is a modern rewrite of the Microsoft BASIC 7.1 PDS / QBX compiler and IDE stack. The project is centered on a native C++20 compiler pipeline that is eventually intended to compile the BASIC IDE itself and replace the legacy BASIC bootstrap compiler.

## Strategic Goals

- **Primary compatibility target:** Microsoft BASIC 7.1 PDS / QBX semantics.
- **Secondary compatibility target:** QB64-PE behavior where it does not conflict with the PDS/QBX target.
- **Compiler toolchains:** GCC and Clang.
- **Language standard floor:** `gnu++20` for compiler and runtime.
- **Target platforms:** Windows, macOS, Linux.
- **Target architectures:** x86-64 and ARM64 (aarch64).
- **Runtime foundation:** Raylib 6.0, standard C++20, and C17 libraries.
- **System dependency policy:** Avoid optional OS libraries that are not consistently available across all three targets.
- **OS API usage:** Native APIs are allowed only when needed and must be implemented for every relevant platform/architecture.

## Repository Layout

- `src/` — Active compiler, IDE, and entry point.
  - `src/qbc.cpp` — Standalone CLI compiler driver.
  - `src/qbx64.bas` — BASIC IDE entry point.
  - `src/compiler/` — C++20 header-only compiler pipeline.
  - `src/ide/` — BASIC IDE modules (`.bi` files).
- `lib/` — Third-party libraries and runtime.
  - `lib/raylib/` — Raylib 6.0 headers and prebuilt static libraries.
  - `lib/src/` — C++20 runtime source files, compiled into `libqbx64.a`.
  - `lib/rtl/<arch>/<os>/` — Compiled runtime library output.
- `inc/` — QBX64 BASIC headers (`.bi` files), including `inc/internal/`.
- `tests/` — Test suite.
  - `tests/compile_tests/` — Feature and regression tests.
  - `tests/qbasic_testcases/` — Smoke tests for historical BASIC sources.
  - `tests/formatter_tests.sh` — Binary BASIC format decoder tests.
- `og/` — Legacy reference compilers (read-only).
- `doc/` — Language and implementation notes.
- `Makefile` — Root build orchestration.

## Compiler Architecture

The compiler (`src/compiler/*.hpp`) is a **header-only C++20 pipeline** so it can be embedded directly into the BASIC IDE via the public C API. All compilation stages are in `.hpp` files; only `src/qbc.cpp` provides a CLI entry point.

### Pipeline Stages

| File | Responsibility |
|------|----------------|
| `version.hpp` | Version constants (`0.2.0`). |
| `util.hpp` | String/file utilities with no compiler dependencies. |
| `source_location.hpp` | `SourceLocation` (file, line, column). |
| `source_reader.hpp` | Source file reading, normalization, and legacy tokenized/binary QB format decoding. |
| `token.hpp` | Token type enum and `Token` struct. |
| `lexer.hpp` | Hand-rolled lexer. |
| `preprocessor.hpp` | `$IF`/`$IFDEF`/`$ELSEIF`/`$ENDIF`/`$INCLUDE`/`$LET` metacommands and source format detection. |
| `diagnostics.hpp` | `Diagnostic` and `DiagnosticSink` for structured errors/warnings. |
| `ast.hpp` | `Expr`/`Stmt` AST hierarchy with `TypeRef` annotations. |
| `parser.hpp` | Recursive-descent parser. |
| `symbol_table.hpp` | `SymbolTable`, `Symbol`, and `Scope`. |
| `type_system.hpp` | `TypeSystem`, `TypeInfo`, and `UserType`. |
| `semantic_analyzer.hpp` | Symbol resolution, type checking, and diagnostic emission. |
| `code_generator.hpp` | C++20 source emission targeting `libqbx64.a`. |
| `formatter.hpp` | BASIC source pretty-printer (currently a passthrough). |
| `compiler.hpp` | Top-level `Compiler` class that owns the pipeline. |
| `qbc_api.hpp` / `qbc_api.bi` | Public C API and matching BASIC `DECLARE LIBRARY` bindings. |

### Public C API

The IDE (and other consumers) use `QBC_*` functions declared in `src/compiler/qbc_api.hpp`:

- `QBC_Initialize`
- `QBC_Shutdown`
- `QBC_GetVersion`
- `QBC_GetHelpText`
- `QBC_IsKeyword`
- `QBC_CheckSyntax`
- `QBC_Format`
- `QBC_ShouldFormat`
- `QBC_CompileFile` / `QBC_CompileFileEx`
- `QBC_ReadSourceFile` / `QBC_ReadSourceFileEx`
- `QBC_Complete`
- `QBC_Hover`

The matching `src/compiler/qbc_api.bi` provides the `DECLARE LIBRARY` surface for `src/qbx64.bas` and the IDE modules.

### CLI Driver

`src/qbc.cpp` parses a case-insensitive command line, builds a `QBC::CompilerOptions` object, and invokes `Compiler::CompileFile`. It then calls `Compiler::CompileGeneratedCpp` to compile the emitted `.cpp` into a native executable using `libqbx64.a` and `libraylib.a`.

Supported switches include `-x`/`-c`, `-e`, `-w`, `-q`, `-m`, `-y`, `-k`, `-z`/`-z0`/`-z1`, `-o`, `-f:<name>=<value>`, `-h`, `-v`, and `--help`.

### Type System

The AST uses a shared `TypeRef` handle. Primitive types map directly to fixed-width C++ types:

- `INTEGER`/`%` → `int16_t`
- `LONG`/`&` → `int32_t`
- `_INTEGER64`/`&&` → `int64_t`
- `SINGLE`/`!` → `float`
- `DOUBLE`/`#` → `double`
- `_FLOAT` → `long double`
- `STRING`/`$` → `QBC::DString`
- `_BYTE`/`%%` → `int8_t`
- `_UNSIGNED` variants → `uintN_t`
- `_OFFSET` → `intptr_t`
- `_BIT` → `QBC::SBit<N>` / `QBC::UBit<N>`
- `TYPE ... END TYPE` → `struct`
- arrays → `std::array` or `std::vector` depending on fixed/dynamic classification

## Array Lowering

- **Fixed arrays** — all dimensions have compile-time known bounds. Lowered to nested `std::array` (e.g. `std::array<std::array<int32_t, 4>, 3>`) with direct nested indexing and compile-time bounds checks where possible.
- **Dynamic arrays** — dimensions are unspecified or runtime bounds. Lowered to `std::vector<T>` with runtime companion variables (`__lb_*`, `__sz_*`) for lower bounds and sizes, supporting `REDIM` and `REDIM _PRESERVE`.

`OPTION BASE` is resolved by the semantic analyzer before code generation.

## Runtime Architecture

The runtime is implemented in `lib/src/` and built into `lib/rtl/<arch>/<os>/libqbx64.a`. It is layered on Raylib 6.0 and standard C++20 libraries.

Major subsystems:

- `qbx64.hpp` / `qbx64.cpp` — Core globals, `_MEM` block type, and `DataStore` for `DATA`/`READ`/`RESTORE`.
- `qbx_console.hpp` — Console output, `PRINT`, `SPC`, `TAB`, `LOCATE`, `CLS`, `INPUT` scaffolding.
- `qbx_graphics.hpp` / `qbx_graphics.cpp` — Raylib graphics: `SCREEN`, `CLS`, `PSET`, `LINE`, `CIRCLE`, `_DISPLAY`, `_NEWIMAGE`, etc.
- `qbx_math.hpp` — Math and type-conversion builtins (`SIN`, `COS`, `SQR`, `ABS`, `SGN`, `INT`, `CINT`, `CLNG`, etc.).
- `qbx_string.hpp` / `qbx_string.cpp` — `DString`, `STRING$`, `SPACE$`, `INSTR`, `SPC`, `print_using*`.
- `qbx_error.hpp` — Error number definitions and `SetError` helpers.
- `qbx_memory.hpp` — `_MEM` helpers and memory scratch helpers.
- `qbx_filesystem.hpp` — `CHDIR`, `MKDIR`, `RMDIR`, `NAME`, `_FILEEXISTS`, `_DIREXISTS`.
- `qbx_codec.hpp` / `qbx_codec.cpp` — Tokenized and binary BASIC source decoding.
- `qbx_legacy.hpp` / `qbx_legacy.cpp` — Legacy `func__*` stubs that delegate to `Graphics` or `Console`.
- `qbx_system.hpp` / `qbx_system.cpp` — OS-level helpers.

Generated code links directly against `libqbx64.a` and `libraylib.a`.

## IDE Architecture

The IDE is written in BASIC and lives in `src/qbx64.bas` and `src/ide/*.bi`. It is now a consumer of the C++ compiler via the `qbc_api` C API rather than a compiler itself.

Key modules:

- `ide_cli.bi` — Command-line parsing and project root resolution.
- `ide_back.bi` — Compiler API integration (`QBC_CheckSyntax`, `QBC_Format`, `QBC_CompileFileEx`, `QBC_ReadSourceFile`).
- `ide_buffer.bi` — Editor buffer and text operations.
- `ide_tui.bi` — Text UI helpers, screen/font handling, and input.
- `ide_dialog.bi`, `ide_menu.bi`, `ide_menubar.bi`, `ide_wm.bi` — UI dialogs, menus, and window manager.
- `ide_state.bi` — IDE state, diagnostics pane, and settings.
- `ide_render.bi`, `ide_input.bi`, `ide_main.bi` — Rendering, input, and main loop.

The IDE can run in compile-only mode (`-x`) and in formatter mode (`-y`).

## Test and Build System

- `make runtime` — builds `libqbx64.a`.
- `make compiler` — builds `qbc`.
- `make ide` — attempts to compile `src/qbx64.bas` into `qbx64`.
- `make all` — builds runtime, compiler, and IDE.
- `make test` — runs `tests/run_tests.sh`, which invokes `tests/assert.sh` for compile and qbasic tests and `tests/formatter_tests.sh` directly.
- `make format` — runs `make format-cpp` and `make format-basic`.

The test suite is anchored at the repo root and does not depend on `internal/temp/compilelog.txt`.

## Reference Sources

When implementing or changing language/compiler/runtime behavior:

1. Gold QB64-PE help docs under `og/qb64pe/internal/help`.
2. QB64-PE MCP tools for keyword semantics.
3. Observed behavior of `og/qb64pe/qb64pe -x -w` on test programs.
4. `og/qbc/` as a design reference, but not for verbatim code.

The ultimate feature-parity milestone is `./qbc src/qbx64.bas -o qbx64` producing a working IDE binary.
