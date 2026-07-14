# QBX64 Compiler & IDE Rewrite Instructions

## Project Overview

This is a **major architectural shift**: the primary QB64 compiler is now a native **C++20** implementation (`src/compiler/`), replacing the previous BASIC compiler. The BASIC IDE (`src/ide/`, `src/qbx64.bas`) remains and consumes compiler services from the C++ header-only pipeline. The runtime remains Raylib-based (`lib/src/`).

The C++ compiler is designed as a **header-only library** (`src/compiler/*.hpp`) plus a thin CLI driver (`src/qbc.cpp`). This dual-mode design allows it to be embedded directly into the BASIC IDE without spawning a subprocess.

The repository produces two root binaries:

- `qbc` (or `qbc.exe`) — standalone command-line compiler driver.
- `qbx64` (or `qbx64.exe`) — BASIC IDE executable, consuming compiler services from the C++ side.

The **ultimate test** is that the C++ compiler can successfully compile the BASIC IDE itself (`src/qbx64.bas`). Reaching that milestone means feature parity with QB64-PE and the BASIC compiler can be permanently deleted.

The code must be professional, modular, and maintainable at all times.

## Strategic Goals (Recorded)

- **Compiler toolchains**: The compiler must work with both **GCC** and **Clang**.
- **Language standard floor**: `-std=gnu++20` is the minimum required C++ standard for compiler/runtime builds.
- **Target platforms**: Windows, macOS, and Linux.
- **Target architectures**: x86-64 and ARM64 (aarch64) where each OS supports them.
- **Runtime foundation**: Runtime is layered on Raylib (latest supported, currently 6.0), standard C++20, and C17 libraries.
- **System library policy**: Avoid dependencies on optional OS libraries that are not consistently available across all three target OSes.
- **OS API usage policy**: Native OS APIs are allowed when needed for runtime capabilities (for example high-performance console I/O), but must be used sparingly and implemented for all relevant platforms/architectures.
- **OS version policy**: No hard floor is imposed if a newer OS API materially improves implementation quality. Example: Windows 7 compatibility is desirable, but using a better API available on newer Windows versions is acceptable.
- **Language compatibility policy**:
  - Microsoft BASIC 7.1 PDS / QBX behavior is the primary compatibility target for new language work.
  - QB64-PE behavior remains an important semantic reference and compatibility target where it does not conflict with BASIC 7.1 PDS / QBX goals.
  - We may intentionally drop legacy features that are no longer meaningful (examples: `TRON`, `TROFF`, `SIGNAL`, `CLEAR`) when justified.
  - Future support for selected Visual Basic 1.0 DOS features is allowed, but never at the expense of BASIC 7.1 PDS / QBX compatibility.

## CLI Standardization (Recorded)

Both `qbc` and `qbx64` must expose a standardized, case-insensitive CLI surface modeled for broad BASIC compatibility, with QB64-PE and Microsoft BASIC 7.1 PDS / QBX behavior in mind.

- **Usage**: `qbc|qbx64 [options] <source file>`
- **Case-insensitive switches**: All CLI switches are case-insensitive.
- **Default output location**: When `-o` is not supplied, output is generated next to the source file.
- **Default output name**: Base name follows source file base name; on Windows append `.exe`.
- **`-o` requirement for formatter mode**: `-o` is mandatory when `-y` is used.

### Common switches for `qbc` and `qbx64`

- `-?`, `-h`, `--help`: Show help text.
- `-v`, `--version`: Show version information.
- `-o <output file>`: Specify output path and optionally override executable name.
- `-e`: Enforce variable declaration even when source has no `OPTION _EXPLICIT` (compilation-scoped only; does not modify source).
- `-w`: Show warnings (for example unused variables).
- `-q`: Quiet mode (suppress progress output, keep warnings/errors).
- `-m`: Monochrome output (disable compiler output colorization).
- `-y`: Format BASIC source instead of compiling; write formatted source to `-o <output file>`.
- `-k`: Syntax-check only; print issues with line/position.
- `-z`, `-z0`: Generate C++ code from source without linking executable (temporary C++ file near source or near `-o` location if specified).
- `-z1`: Compile executable and keep generated C++ file (temporary C++ file near source or near `-o` location if specified).
- `-x`, `-c`: Accepted by both binaries. In `qbx64`, disables the IDE and compiles only (console mode). In `qbc`, silently ignored — it is always compile-only by nature.
- `-f[:setting=value]`: Compiler/formatter settings.

Supported `-f` settings:

- `-f:DebugInfo=[true|false]`: Embed C++ debug info (default `true`).
- `-f:StripDebugSymbols=[true|false]`: Strip C++ symbols (default `false`).
- `-f:OptimizationLevel=[0|1|2|3]`: Optimization level (default none).
- `-f:OptimizeCppProgram=[true|false]`: Enable high-level optimization (default `false`).
- `-f:EnableLTO=[true|false]`: Enable link-time optimization (default `false`).
- `-f:ExtraCppFlags=[string]`: Extra C++ compiler flags.
- `-f:ExtraLinkerFlags=[string]`: Extra linker flags.
- `-f:OverrideCppCompiler=[name|path]`: Override C++ compiler (path or executable name).
- `-f:AutoIndentSize=[integer]`: Formatter indent width (default `4`).
- `-f:AutoLayout=[true|false]`: Formatter auto single-spacing (default `true`).
- `-f:KeywordCapitals=[true|false]`: Upper-case keywords (default `true`).
- `-f:KeywordLowercase=[true|false]`: Lower-case keywords (default `false`).

### `qbx64`-only switches

- `-l:<line number>`: Load source in IDE and move cursor to given line when possible.

## Repository Structure

- `og/` — Legacy compilers, **read-only reference only**. Do not modify.
  - `og/qb64-sdl/` — Historical SDL-based QB64.
  - `og/qb64/` — Last "official" QB64 compiler.
  - `og/qb64pe/` — Latest QB64-PE. Used to **bootstrap** any remaining BASIC IDE code during transition. Its binary is `og/qb64pe/qb64pe` (or `.exe`).
  - `og/compiler_basic/` — The old BASIC compiler modules (`.bi` files), kept as reference. No longer used in active compilation.
  - `og/qbc/` — The original qbc C++ QB64 compiler, **read-only reference only**. Do not modify. Study this for algorithm and language coverage reference. Key directories:
    - `og/qbc/src/` — Compiler pipeline: lexer, parser framework, binder, code generator.
    - `og/qbc/language/` — Per-statement/function C++ runtime snippets (SDL1-based, must be ported to Raylib).
    - `og/qbc/lib/zopfli/` — Zopfli/deflate implementation (can be salvaged into `lib/`).
    - `og/qbc/data/` — Generated tables from the language/macro system.
    - `og/qbc/obsolete/` — Legacy Bison/Flex parsers kept for historical reference.
- `inc/` — QBX64 BASIC header (.bi) files.
  - `inc/internal/` — Internal auto-included files.
- `lib/` — Third-party libraries and our C++20 runtime.
  - `lib/raylib/include/` — Raylib 6.0 headers.
  - `lib/raylib/lib/<arch>/<os>/` — Raylib static libraries (Linux, macOS, Windows across x86-64 and aarch64).
  - `lib/src/` — C++20 runtime source files (`.cpp`, `.hpp`). Built into `libqbx64.a`.
  - `lib/rtl/<arch>/<os>/` — Output location for the compiled runtime library (`libqbx64.a`).
- `src/` — Compiler, IDE, and related sources.
  - `src/qbx64.bas` — Main entry point for the BASIC IDE.
  - `src/compiler/` — **C++20 compiler** (the primary, active compiler). Header-only pipeline plus a CLI driver. See *Compiler Architecture* below.
  - `src/ide/` — BASIC IDE modules (`.bi` files), including CLI, logger, status, and TUI framework.
    - `src/ide/tui/` — TUI framework (rewritten; adapts to window resizes, no B&W modes).
- `tests/` — Test suite. Contains `compile_tests/` and `qbasic_testcases/`. Add new tests to `compile_tests/` especially for features unique to QBX64.

## Reference Sources

- **Gold docs first:** Before implementing or changing any language/compiler/runtime feature, consult the gold QB64-PE help docs under `og/qb64pe/internal/help` and align behavior with that reference unless an explicit deviation is requested.
- **QB64-PE MCP:** Use the `qb64pe` MCP tools for keyword lookup, wiki documentation, and language semantics. Primary source of truth for QB64-PE behavior.
- **OG Compiler (`og/qb64pe/qb64pe -x -w`):** Run test programs to observe gold behavior. Read source under `og/` to understand how things are implemented — then rewrite cleanly.
- **qbc Reference:** Read `og/qbc/src/`, `og/qbc/language/`, and `og/qbc/doc/` to understand the compiler pipeline and per-statement runtime patterns. Do not copy code verbatim; understand the design and implement it cleanly following our conventions.

## Coding Constraints & Guidelines

- **No Shell Commands:** Avoid `system()`, `popen()`, `uname`, or any subprocess invocation in the runtime or compiler. Use **Raylib** or **standard C/C++ libraries** instead.
- **No `ON ERROR` in Compiler/IDE Code:** Do not use `ON ERROR GOTO`, `ON ERROR RESUME NEXT`, or any `ON ERROR` variant anywhere in `src/compiler/` or `src/ide/`. These are language features for user programs; internal code uses structured checks (`_FILEEXISTS`, `_DIREXISTS`, etc.).
- **OS-Specific Code:** Must cover Windows, Linux, and macOS. Use `$IF` metacommands in BASIC or `#ifdef` in C++:
  - BASIC: check `MACOSX` first (it also defines `LINUX`), then `LINUX`, then `WINDOWS`.
  - C++: use `__APPLE__`, `__linux__`, `_WIN32` guards, always in that order.
- **Logging:** Use Raylib `TraceLog` in C++ runtime/compiler code; avoid custom loggers.
- **C++ Namespacing & Types:**
  - **Never use the `using` keyword** (e.g., `using namespace std;`). Always use fully qualified names (`std::string`, `QBC::String`).
  - **Standard types only**: use `<cstdint>` types directly (`int32_t`, `uint8_t`, `int64_t`). No custom aliases like `Int32` or `Byte`.
- **C++ Style Source of Truth:**
  - When editing C++ files, follow the root `.clang-tidy` style and checks.
  - Keep naming, formatting, and modern C++ usage aligned with `.clang-tidy` guidance before and after each change.
  - The `.clang-tidy` configuration enforces these exceptions for generated code: functions matching `^(QBC_.*|qbx_.*|func_.*|sub_.*)$` and constexpr functions matching `^(func_.*|sub_.*)$` are exempt from CamelCase rules to match their specialized naming (e.g., `func_instr`, `sub_setup`).
- **Naming Conventions:** Strictly follow the project conventions defined below.

## Build and Test Commands

### Build

The root `Makefile` orchestrates everything.

- Build the C++20 runtime (`libqbx64.a`):

  ```sh
  make runtime
  ```

- Build the standalone C++20 compiler driver (`qbc` binary):

  ```sh
  make compiler
  ```

- Build the BASIC IDE (`qbx64` binary):

  ```sh
  make ide
  ```

- Build both:

  ```sh
  make all
  ```

### Tests

- Run the full test suite with the newly built `qbc`:

  ```sh
  make test
  ```

- Run specific test suites:

  ```sh
  # Compile tests only
  ./tests/compile_tests.sh ./qbc

  # QBasic smoke tests only
  ./tests/qbasic_tests.sh ./qbc

  # Formatter tests only
  ./tests/formatter_tests.sh ./qbc
  ```

- Filter by test category or pattern:

  ```sh
  ./tests/assert.sh ./tests/compile_tests.sh ./qbc arrays
  ./tests/assert.sh ./tests/compile_tests.sh ./qbc strings
  ```

- Do not assume `internal/temp/compilelog.txt` is emitted. Test scripts must handle its absence.
- Test naming hygiene: if a test file name or test directory name is unclear or misleading, rename it to a behavior-driven name when touching that test area.
- When adding new tests, place them in `tests/compile_tests/` and follow behavior-driven naming (e.g., `tests/compile_tests/arrays_redim_preserve.bas`).

## Quick Reference: Common Development Tasks

### Compile a single BASIC file

```sh
./qbc src/test.bas
```

### Compile and keep generated C++ source for inspection

```sh
./qbc -z1 src/test.bas
```

### Format a BASIC source file in-place

```sh
./qbc -y src/myfile.bas -o src/myfile.bas
```

### Syntax-check only without compilation

```sh
./qbc -k src/test.bas
```

### Build with optimizations enabled

```sh
make RELEASE=1 all
```

### Format C++ code (uses clang-format)

```sh
make format-cpp
```

### Format BASIC code (uses QB64-PE formatter)

```sh
make format-basic
```

### Clean build artifacts

```sh
make clean
```

### Test a specific feature (e.g., arrays)

```sh
./tests/assert.sh ./tests/compile_tests.sh ./qbc arrays
```

## Runtime Architecture (C++20 & Raylib)

- Written in **C++20** (gnu++20), built on **Raylib 6.0**.
- Source files in `lib/src/` grouped by domain (console, filesystem, graphics, math, memory, string, system).
- Compiles to `lib/rtl/<arch>/<os>/libqbx64.a`.
- Generated C++ from the compiler links directly against `libqbx64.a` and `libraylib.a`.
- **Optional Arguments**: use overloaded functions or `std::optional`. No legacy bit-mask padding.
- **Runtime language snippets**: Port the per-statement/function C++ snippets from `og/qbc/language/*.hh` to our Raylib-based runtime. Each `og/qbc/language/foo.hh` contains inline C++ that implements a BASIC statement or function — replace SDL1 calls with Raylib equivalents and integrate into `lib/src/`.

### Array Lowering Strategy (Fixed vs Dynamic)

The compiler distinguishes between **fixed-size** and **dynamic** arrays at code generation time for cleaner, more efficient C++:

#### Fixed-Size Arrays

- **Detection**: All dimensions have compile-time known bounds (numeric literals or CONST values)
- **Lowering**: `std::array` with nested dimensions (e.g., `std::array<std::array<int32_t, 4>, 3>` for 2D array)
- **Indexing**: Nested bracket syntax (`arr[i][j]` for 2D) instead of flat row-major
- **Bounds**: Compile-time checks for literal indices; runtime `array_check()` for variable indices
- **No REDIM**: Fixed arrays cannot be resized; `REDIM` on fixed arrays is a semantic error
- **Scope**: Works for local, global, and UDT member arrays

#### Dynamic Arrays

- **Detection**: Arrays with unspecified dimensions (`DIM arr()`) or bounds that are not compile-time constants
- **Lowering**: `std::vector<T>` with companion runtime variables `__lb_*` (lower bounds) and `__sz_*` (sizes)
- **Indexing**: Flat row-major calculation using companion variables for stride/offset
- **Bounds**: Runtime validation via companion variables on every REDIM
- **REDIM Support**: Supports `REDIM` and `REDIM PRESERVE` with optional `_RETAIN` for multi-dimensional arrays
- **Scope**: Works for local, global, and UDT member arrays

#### Example Generated Code

```basic
' BASIC source
DIM fixed(0 TO 2, 0 TO 3) AS LONG
DIM dynamic() AS LONG
REDIM dynamic(0 TO 5, 0 TO 3)
fixed(1, 2) = 100
dynamic(3, 1) = 200
```

```cpp
// C++ for fixed array
std::array<std::array<int32_t, 4>, 3> VAR_ARR_fixed;
VAR_ARR_fixed[1][2] = 100LL;  // Direct nested indexing

// C++ for dynamic array
std::vector<int32_t> VAR_ARR_dynamic;
int64_t VAR_ARR_dynamic__lb_0 = 0LL, VAR_ARR_dynamic__sz_0 = 0LL;
int64_t VAR_ARR_dynamic__lb_1 = 0LL, VAR_ARR_dynamic__sz_1 = 0LL;
// ... initialization code ...
VAR_ARR_dynamic[static_cast<size_t>(
    (3LL - VAR_ARR_dynamic__lb_0) * VAR_ARR_dynamic__sz_1 + 
    (1LL - VAR_ARR_dynamic__lb_1)
)] = 200LL;  // Flat row-major indexing
```

Benefits:

- Fixed arrays have **zero runtime overhead** for index calculation
- Nested indexing is **natural and efficient** in C++
- Bounds checking can be **compile-time validated** for literals
- **Memory layout** is standard C++ `std::array`, enabling direct C++ interop
- **OPTION BASE** is resolved by the semantic analyzer before code generation

## Compiler Architecture

The compiler (`src/compiler/`) is a **header-only C++20 pipeline** plus a thin CLI entry point. All pipeline stages are implemented in `.hpp` files so the compiler can be embedded into the BASIC IDE without any `.cpp` linkage requirements for compiler services. A single `main.cpp` provides the standalone `qbc` CLI.

### Pipeline Stages (each in its own `.hpp`)

| File | Responsibility |
|---|---|
| `util.hpp` | Shared string/file utilities (`Util` namespace); no dependency on other compiler headers |
| `version.hpp` | Compiler version constants (`VersionMajor`, `VersionMinor`, `VersionRevision`, `VersionString`) |
| `source_location.hpp` | `SourceLocation` (file, line, col) |
| `source_reader.hpp` | Reads and normalizes source files; handles file includes and tokenized/binary QB source formats |
| `token.hpp` | Token type enum and `Token` struct with source location |
| `lexer.hpp` | Hand-rolled lexer. No re2c, no generated tables. |
| `preprocessor.hpp` | Handles `$IF`/`$IFDEF`/`$INCLUDE`/`$LET` metacommands; resolves conditional compilation before parsing |
| `diagnostics.hpp` | `Diagnostic` struct, `DiagnosticSink` — structured error/warning output |
| `ast.hpp` | AST node hierarchy: `Expr` and `Stmt` subtypes, `AstNode` base |
| `parser.hpp` | Recursive-descent parser. No boost, no yacc/bison. |
| `symbol_table.hpp` | `SymbolTable`, `Symbol`, `Scope` — type-safe, no raw maps of strings |
| `type_system.hpp` | `Type`, `TypeInfo`, `UserType` — mirrors qbc's types.hh but clean |
| `semantic_analyzer.hpp` | Walks the AST, resolves symbols, type-checks, emits diagnostics |
| `code_generator.hpp` | Traverses the type-annotated AST, emits valid C++20 source |
| `formatter.hpp` | Pretty-prints BASIC source from AST (for IDE format-on-save) |
| `compiler.hpp` | Top-level `Compiler` class that owns all stages; primary include |

### Public C API (`src/compiler/qbc_api.hpp` + `src/compiler/qbc_api.bi`)

`qbc_api.hpp` defines the compiler service ABI consumed by the IDE side. The compiler implementation is header-only; no standalone compiler `.cpp` unit is required by IDE integration for compiler services. All strings are null-terminated C strings. Most functions return 0 on success, non-zero on error. `qbc_api.bi` provides the matching `DECLARE LIBRARY` bindings for the BASIC IDE.

```c
// Initialize/teardown (call once)
int  QBC_Initialize(void);
void QBC_Shutdown(void);

// Syntax check: source in memory → JSON diagnostics out
int QBC_CheckSyntax(const char* source, int sourceLen,
                    char* diagOut, int diagOutMax);

// Format source in memory → formatted source out
int QBC_Format(const char* source, int sourceLen,
               char* outText, int outMax);

// Compile a .bas file to a native executable
int QBC_CompileFile(const char* inputPath, const char* outputPath,
                    char* errOut, int errOutMax);

// Get insert-mode completions at (line, col) in source
int QBC_Complete(const char* source, int sourceLen,
                 int lineNo, int colNo,
                 char* outText, int outMax);

// Get hover info / signature help at (line, col)
int QBC_Hover(const char* source, int sourceLen,
              int lineNo, int colNo,
              char* outText, int outMax);
```

The BASIC IDE consumes these services via `DECLARE LIBRARY` — see `src/compiler/qbc_api.bi`:

```basic
DECLARE LIBRARY "qbc_api"
    FUNCTION QBC_Initialize& ()
    SUB QBC_Shutdown ()
    FUNCTION QBC_CheckSyntax& (source AS STRING, BYVAL sourceLen AS LONG, diagOut AS STRING, BYVAL diagOutMax AS LONG)
    FUNCTION QBC_Format& (source AS STRING, BYVAL sourceLen AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_CompileFile& (inputPath AS STRING, outputPath AS STRING, errOut AS STRING, BYVAL errOutMax AS LONG)
    FUNCTION QBC_Complete& (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
    FUNCTION QBC_Hover& (source AS STRING, BYVAL sourceLen AS LONG, BYVAL lineNo AS LONG, BYVAL colNo AS LONG, outText AS STRING, BYVAL outMax AS LONG)
END DECLARE
```

### CLI Driver (`src/qbc.cpp`)

Thin wrapper around `Compiler` (from `compiler.hpp`) that handles flags, invokes the pipeline, and shells out to `$CXX` to compile the emitted `.cpp` file. Compiles into `qbc` (or `qbc.exe`) and replaces the old BASIC compiler CLI role.

### Language Coverage Source

Use `og/qbc/language/*.hh` as the authoritative catalog of which BASIC statements and functions need to be supported and what their C++ implementation looks like. Each file represents one statement/function. Port the logic to our Raylib-based runtime in `lib/src/`, replacing all SDL1 calls.

### Header-Only Design & Incremental Testing

The compiler pipeline in `src/compiler/*.hpp` is designed as a header-only library for embedding into the BASIC IDE:

- **Changes to compiler headers** (`src/compiler/*.hpp`) can be tested immediately by running `make compiler` (builds the CLI driver `qbc`) without recompiling the IDE.
- **Header-only invariant:** Compiler `.hpp` files must not require `.cpp` linkage. If you find yourself needing a `.cpp` file for compiler code, move that logic to a `.hpp` template or reconsider the design.
- **After editing compiler headers**, run `make compiler && make test` to verify the changes don't break the compiler CLI or any language feature.
- **IDE integration:** When the IDE is rebuilt with `make ide`, it picks up the latest compiler headers via `#include` automatically.

## IDE and TUI Architecture

- The IDE is BASIC, lives in `src/qbx64.bas` and `src/ide/`. It is now a **consumer** of the C++ compiler library via `DECLARE LIBRARY`.
- The TUI in `src/ide/tui/` has been rewritten: no legacy PDS Toolbox code, adapts to window resizes, no B&W mode constraints.
- IDE services (syntax highlighting, format-on-save, live diagnostics, build) all route through the `qbc_api.hpp` C API.

## Key Conventions

- **BASIC Sources:** Pseudo-namespaces. One namespace per `.bi` file. `snake_case.bi` filenames. Guard with `$INCLUDEONCE`.
- **C++ Sources:** C++20. Modern, clean paradigms only.
- **BASIC Naming:**
  - `Namespace_VerbNoun` / `Namespace_TypeName` for exported members.
  - `__Namespace_Internal` for private globals.
  - `lowerCamelCase` for local variables.
- **C++ Naming:**
  - **Types**: `CamelCase` (e.g., `CodeGenerator`, `AstNode`).
  - **Functions**: `CamelCase` (e.g., `ProcessFile()`, `Match()`).
  - **Variables**: `camelCase` (e.g., `current`, `tok`).
  - **Constants**: `CamelCase` for `constexpr` variables (e.g., `MaxDepth`); `camelBack` for non-constexpr `const` (e.g., `maxRetries`); global non-static constants use `camelBack` with `g_` prefix (e.g., `g_maxDepth`); `UPPER_SNAKE_CASE` for macros.
  - **Filenames**: `snake_case` matching the primary class (e.g., `semantic_analyzer.hpp`, `token.hpp`).
- **C++ Standard Types (MANDATORY):**
  - **Always use `<cstdint>` types:** `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `int64_t`, `uint64_t`, `uintptr_t`, `std::size_t`.
  - **Never use legacy types:** No `int`, `long`, `short`, `unsigned int`, etc. Exceptions: `char`, `signed char`, `unsigned char` for byte/character operations; `bool` for logical values; `float`, `double` for IEEE floats (not for fixed-width constraints).
  - **Rationale:** Portable, unambiguous sizes across all platforms (Windows/macOS/Linux, x86-64/aarch64). Ensures binary compatibility and prevents subtle bugs from platform-dependent type sizes.
  - **Generated code example:** `VAR_INT32_i` uses `int32_t i;`, `VAR_UINT64_result` uses `uint64_t result;`.
- **Generated Code Naming (critical for BASIC variable uniqueness):**
  - Functions: `FUNC_MyFunction`
  - Subroutines: `SUB_MySub`
  - Types/Structs: `TYPE_MyStruct`
  - Variables: `VAR_<CPPTYPE>_name` (e.g., `VAR_INT32_i`, `VAR_STRING_s`, `VAR_FLOAT64_result`). BASIC allows `i%`, `i&`, `i$` in the same scope — the prefix disambiguates.
- Arrays must declare both bounds explicitly.
- **Never use type symbols** (`%`, `%%`, `&`, `!`, `#`) except in function names where `AS TYPE` is not supported.
- **Boolean Logic:** Prefer `_ANDALSO` and `_ORELSE` for short-circuit evaluation.
- **Paths (BASIC IDE):** Resolve project-relative files against `_STARTDIR$`. Walk parent directories to locate the repo root before composing `lib/`, `inc/`, and `tests/` paths.

## Language Features & QB64-PE Semantics

- **DIM vs REDIM**:
  - `DIM` declares variables with optional initializers (`DIM x = 42`, `DIM arr(10) = {1, 2, 3}`).
  - `REDIM` redimensions existing dynamic arrays only. No initializers — `REDIM x = value` is a syntax error ("REDIM does not support initializers").
- **Arrays**: Declare bounds explicitly in both DIM and REDIM (`DIM arr(1 TO 10)`, `REDIM arr(1 TO 20)`).
- **Array bounds validation**:
  - **Fixed-size arrays** (compile-time bounds): Compiler enforces `lower <= upper` at compile time. Invalid bounds like `DIM arr(5 TO 2)` produce a compile error.
  - **Dynamic arrays** (runtime bounds): If bounds are computed at runtime and `lower > upper`, the runtime calls `QBC::SetError(5, ...)` and returns 0 for array size. Array operations then fail gracefully with error handling.
  - **OPTION BASE behavior** (IN PROGRESS):
    - When `OPTION BASE 1` is set and user writes `DIM arr(0)`:
      - This is interpreted as `DIM arr(1 TO 0)` (implicit lower bound = 1, upper = 0)
      - Should be an error: invalid bounds error at compile time
      - Current status: Explicit bounds (e.g., `DIM arr(1 TO 0)`) correctly error; implicit bounds case needs fix
    - `TYPE` definitions respect OPTION BASE and error correctly when array bounds are invalid
- Use the **QB64-PE MCP** tools for definitive semantics when in doubt.

## Allowed Modifications

- Modify code in `src/`, `lib/src/`, `inc/`, `tests/`, `.github/`, and the root `Makefile`.
- Update `.github/copilot-instructions.md` whenever architecture or workflow changes.
- **Do not modify** files in `og/` unless explicitly requested. It is a read-only reference directory.

## Active TODOs

Track these in priority order. Remove entries when resolved.

### Phase 1 — C++ Compiler Foundation — HIGH PRIORITY

1. **Implement `token.hpp` + `lexer.hpp`**: Hand-rolled lexer with no re2c dependency. Model the token set on `og/qbc/src/tokens.hh` but clean it up to our naming conventions.
2. **Implement `ast.hpp`**: Clean expression and statement AST hierarchy. Study `og/qbc/src/expr.hh`, `og/qbc/src/stmt.hh` for coverage but rewrite to modern C++20 (`std::variant` or virtual dispatch).
3. **Implement `parser.hpp`**: Recursive-descent parser. Study `og/qbc/src/parser_*.hh` for precedence and grammar reference — but write it clean, no boost-spirit idioms.
4. **Implement `symbol_table.hpp` + `type_system.hpp`**: Clean rewrite from `og/qbc/src/symtables.hh` and `og/qbc/src/types.hh`.
5. **Implement `semantic_analyzer.hpp`**: AST walk, symbol resolution, type checking, diagnostic emission.
6. **Implement `code_generator.hpp`**: Emit C++20 targeting `libqbx64.a`. Model on `og/qbc/src/compile.cc` but adapt to our runtime API.
7. **Implement `formatter.hpp`**: BASIC source pretty-printer for IDE format-on-save.
8. **Implement `qbc_api.hpp` + `qbc_api.bi` integration surface**: Keep compiler service integration header-first and compatible with header-only pipeline consumption by the IDE.
9. **CLI driver `qbc.cpp`**: Thin wrapper that calls `Compiler`, handles flags, invokes `$CXX` on emitted `.cpp`.
10. **Update `Makefile`**: Add rules for C++ compiler build, shared lib, and update `make compiler` / `make all`.

### Phase 2 — Runtime Language Coverage — MEDIUM PRIORITY

1. **Port `og/qbc/language/*.hh` snippets to `lib/src/`**: Each file is a per-statement/function SDL1-based C++ runtime snippet. Replace SDL1 calls with Raylib equivalents and integrate into the runtime. Priority order: strings, file I/O, math, console I/O, graphics.
2. **Salvage `og/qbc/lib/zopfli/`** into `lib/` for deflate/inflate support (`_DEFLATE`, `_INFLATE` builtins).
3. **Implement remaining runtime builtins**: `func__base64decode`, `func__base64encode`, and others pending from the prior roadmap.

### Phase 3 — IDE Integration — MEDIUM PRIORITY

1. **Update BASIC IDE to use C API**: Replace in-process BASIC compiler calls in `src/ide/` with `DECLARE LIBRARY` bindings from `qbc_api.bi`.
2. **Live diagnostics via `QBC_CheckSyntax`**: Wire `IDEBack_LiveSyntaxCheck` to the C API call.
3. **Format-on-save via `QBC_Format`**: Wire IDE formatter action to the C API call.

### Phase 4 — Ultimate Test — HIGH PRIORITY (milestone gate)

1. **Compile the BASIC IDE with the C++ compiler**: `./qbc src/qbx64.bas -o qbx64` must produce a working IDE binary. This is the feature-parity milestone. Once it passes, `src/compiler_basic/` is deleted and the BASIC bootstrap is retired.

## Recently Completed (Latest Session)

 ✅ **Architecture Shift to C++ Compiler**: Defined qbc-based C++20 compiler as primary; BASIC compiler `.bi` files removed from `src/compiler/`; header-only pipeline design with C API (`qbc_api.hpp`/`qbc_api.bi`) adopted.
 ✅ **C++20 Compiler Scaffolded**: All pipeline headers in place in `src/compiler/`; C API surface defined in `qbc_api.hpp` with matching `qbc_api.bi` BASIC bindings.
 ✅ **Runtime Helper Functions (Batch 1)**: Implemented `array_check()` and `print_using*()` family.
 ✅ **Error Handling Alias**: Added `#define new_error var_int32_new_error`.
 ✅ **String Functions (Batch 2)**: Implemented `String::InStr()` and `func_spc()`.
 ✅ **Codegen Fix for InStr**: Removed legacy bitmask padding from INSTR codegen.
 ✅ **Legacy Test Cleanup**: Removed `tests/compile_tests/qb64pe/` and defunct test categories.
 ✅ **TUI Module Rewrite**: Replaced PDS Toolbox modules; new TUI handles window resizes.
 ✅ **IDE In-Process Workflows**: IDE actions use compiler entry points directly.
 ✅ **In-Memory Live Syntax Checks**: `IDEBack_LiveSyntaxCheck` needs no temp files.
 ✅ **Project Root Resolution**: Compiler and IDE walk parent directories from `_STARTDIR$`.
 ✅ **Test Harness Refresh**: Shell tests are repo-root-anchored, tolerate missing compilelog.

- Gold behavior is authoritative; gold implementation quality is not.
