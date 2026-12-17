# QBX64 — Agent Instructions

QBX64 is a self-contained, multi-platform QuickBASIC 4.5 and QB64-PE compatible CLI compiler and runtime targeting C++20 (`gnu++20`).

---

## 1. Quickstart: Build & Test Commands

Always verify that commands run cleanly before and after making changes.

```bash
make runtime      # Build lib/libqbx64.a from src/runtime/
make compiler     # Build qbc (standalone CLI driver)
make all          # runtime + compiler
make test         # Run full test suite with native test_runner
make test ARGS="[arrays]"         # Run a single test category
make test ARGS="[strings],[math]" # Run multiple test categories
make format       # Format C++ (clang-format) and BASIC (qbc -y)
make release      # Clean and build with RELEASE=1 optimizations
make clean        # Remove build/ and generated compiler, runtime, and test outputs
```

### Native Catch2 Test Runner

Tests are orchestrated by a native C++20 Catch2 v3.16.0 test runner (`test_runner` / `test_runner.exe`):

```bash
./test_runner [arrays]            # Run tests in tests/compile_tests/arrays/
./test_runner [qbasic]            # Run legacy QBasic smoke test suite
./test_runner --compiler ./my_qbc # Use custom compiler path
./test_runner --list-tests        # List all available test cases
```

- Test cases live in `tests/compile_tests/<category>/` and `tests/qbasic_testcases/`.
- Test cases **must** use `_ECHO` (never `PRINT`) and exit with `SYSTEM` (never `END`) to avoid hanging automated runners.
- Expected error diagnostics are defined in `.err` files; compiler flag overrides use `.flags`.
- **Targeted vs. Full Test Runs**: Running the entire test suite takes a long time (~20+ minutes). Prefer targeted Catch2 category or section filters (e.g., `./test_runner "[category]"`, `./test_runner "compile/cat" -c "<case>"`) for localized changes, and run the full test suite only for large, cross-cutting, or sweeping changes.

---

## 2. Strategic Goals & Compatibility Targets

- **Primary Compatibility**: Microsoft QuickBASIC 4.5.
- **Modern Baseline**: Latest QB64-PE release (v4.7.0).
- **Secondary Targets**: PDS 7.1 / VBDOS 1.0 (`ON LOCAL ERROR`, `LOCAL`, `CALLS`, `ON SIGNAL`, `ON UEVENT`, `_`-prefixed extensions).
- **Limit-Removing Policy**: QB64-PE is a limit-removing compiler. Never introduce arbitrary limits, fixed-size buffers, maximum counts, or restrictions unless strictly required by the underlying implementation, operating system, external API, or language specification.
- **Documentation & Verification Order**: Always consult the `qb64pe-wiki` MCP first before assuming language/runtime semantics:
  1. QuickBASIC 4.5 / PDS 7.1 / VBDOS 1.0 features: `doc/MS-BASIC/`.
  2. QB64-PE extensions, enhancements, and changes: `doc/extensions/` and verify via `qb64pe-wiki` MCP.
  3. Fallback documentation: `doc/QB64-PE/`.
  4. Runtime/compiler source verification: inspect `../QB64pe/` whenever documentation alone is insufficient. Preserve QB64-PE semantics unless a documented extension specifies otherwise.
- **No Ad-Hoc Special Cases**: Question per-keyword or single-builtin workarounds; handle statement vs. function rules uniformly via `Builtins` / `TokenKind` and verify behavior consistently across Windows, Linux, and macOS.
- **Toolchains**: Clang hard requirement (LLVM-MinGW for Windows, Apple Clang for macOS, standard Clang for Linux); C++20 (`gnu++20`) minimum.
- **Platforms**: Windows, macOS, Linux on both x86-64 and ARM64.
- **Zero Third-Party Runtime Dependencies**: Self-contained C++20 runtime using native OS APIs (Win32, Cocoa, X11, WASAPI, ALSA, AudioQueue) and standard libraries.

---

## 3. Repository Layout & Location Scoping

The compiler has a directory-scoped guide. The runtime instructions are in this file.

| Subsystem | Path | Scoped Instructions | Responsibilities |
| --------- | ---- | ------------------- | ---------------- |
| **Compiler** | `src/compiler/` | [src/compiler/AGENTS.md](src/compiler/AGENTS.md) | Header-only C++20 pipeline (`lexer`, `parser`, `semantic analyzer`, `codegen`) and CLI driver (`qbc.cpp`). |
| **Runtime** | `src/runtime/` | [Runtime Foundation](#runtime-foundation) | Self-contained C++20 runtime library (`lib/libqbx64.a`): graphics, audio, console, OS. |
| **Driver** | `src/compiler/qbc.cpp` | [src/compiler/AGENTS.md](src/compiler/AGENTS.md) | Standalone CLI driver compiling to `qbc[.exe]` in repo root and orchestrating multi-TU compilation and linking. |
| **Headers** | `inc/` | — | BASIC standard header files (`.bi`). |
| **Tests** | `tests/` | — | Catch2 runner (`tests/catch2/`), compile tests, legacy smoke tests. |
| **Docs** | `doc/` | [doc/LEARNINGS.md](doc/LEARNINGS.md) | Language extension notes, reference docs, and architectural learnings archive. |

---

## 4. Subsystem Architecture Overview

### Compiler Pipeline (`src/compiler/`)

Detailed guide: [src/compiler/AGENTS.md](src/compiler/AGENTS.md)

- **Header-Only C++20 Pipeline**: Single source of truth for types, diagnostics, and code emission.
- **CLI Switches**: `-x` (executable, default), `-c` (compile only), `-o <out>`, `-e` (`OPTION _EXPLICIT`), `-w` (warnings), `-q` (quiet), `-m` (monochrome), `-y` (format source), `-k` (syntax check), `-z` (C++ only), `-f:<key>=<val>`.
- **Strict Procedure Dichotomy**: Procedures returning values are strictly `FUNCTION`s; statement calls without receiving the return value are rejected unless invoked via `CALL[S]` to discard.
- **Reserved Keywords**: All keywords and built-in names are strictly reserved (no exemptions for variables, types, or members).
- **AST Cloning for Global Thunks**: `ON ERROR GOTO` and `ON TIMER GOSUB` duplicate the main module AST in dispatch thunks (`QBC_GlobalErrorDispatch`) to prevent stack corruption during unstructured jumps.
- **Emitted C++**: Functions use `FUNC_Name`, subroutines use `SUB_Name`, records use `TYPE_Name` aliases with fields `mbr_<ordinal>`, and local storage uses `VAR_<CPPTYPE>_name`. Emitted flush-left (0 leading indentation) for maximum compilation throughput.

### Runtime Foundation

- Keep `qbx.cpp` and `qbx.hpp` at the root of `src/runtime/`. Put runtime headers and implementations in the directory that owns their functionality. Use filenames for includes within a directory and paths relative to `src/runtime/` for cross-directory includes. Place runtime objects and dependency files under `build/runtime/`.
- **Dependency Hierarchy**: C++20 stdlib -> C stdlib -> POSIX -> Clang intrinsics -> OS APIs as last resort. No external frameworks (no SDL, raylib, or GLFW). No assembly language.
- **Threading Model**: Compiled BASIC user code runs on a secondary thread (`qbx_main`). Process main thread runs window event loop and OpenGL context. Window and OpenGL calls dispatch via `QBX::MainLoop::RunOnMainThread()`.
- Use OpenGL hardware acceleration with a software rasterizer fallback. Use Win32, Cocoa, and X11 for windowing and WASAPI, AudioQueue, and ALSA for audio.
- Dispatch display mutations from BASIC builtins through `QBX::MainLoop::RunOnMainThread()`. Track the selected mouse cursor independently of visibility and pointer lock. Reapply it on bare `_MOUSESHOW` and window cursor events. Release owned cursors on replacement and window teardown.
- **Process Lifecycle**: `SYSTEM [code]` immediately exits without prompting. `END [code]` prompts for keypress. Tests must use `SYSTEM`.
- **Output**: Test cases must use `_ECHO` to write deterministically to `stdout`.
- Raise runtime errors through `QBX::Error::Raise(Error::Code::..., line, file)`. Check errors before polling events and keep the resume jump in the generated function. Put longer dispatch paths in helpers to keep `QBC_ERROR_CHECK` compact.
- Keep `_MEM` descriptors trivially copyable. Use the shared lifetime ID for raw views and allocations, and hold `Memory::AcquireAccess` through checked reads or writes.
- Pass `-D_CRT_SECURE_NO_WARNINGS` on Windows. The UCRT omits POSIX `ssize_t` and `recv` returns `int`. Use `__mingw_snprintf` for string conversions that require 80-bit x87 `long double` precision.
- On macOS, use `_NSGetEnviron()` from `<crt_externs.h>` for environment traversal and silence GLU deprecation warnings on Clang.

---

## 5. Coding Conventions

- **Subprocess Spawning**: Restricted exclusively to `QBX::Process` (runtime) and `QBC::Process` (compiler). Never call `system()`, `popen()`, `fork()`, `exec*()`, or `CreateProcess` directly.
- **C++ Standards**:
  - `gnu++20` standard floor.
  - Never use `using namespace std;` — always fully qualify standard types.
  - Use `<cstdint>` fixed-width types (`int32_t`, `uint8_t`, `intptr_t`).
  - No magic numbers: use named constants and typed `enum class` enumerators.
  - No raw keyword string matching for dispatch: use `TokenKind` and the `Builtins` registry.
  - On Windows, always define `NOMINMAX` before including `<windows.h>`.

---

## 6. Diagnostic & Error Message Style

Compiler diagnostic messages must follow these rules:

1. **Mention the offending item**: `'x'`, `'foo'`.
2. **Capitalize first letter**, write as a sentence fragment, and do **not** add a trailing period.
3. **Quote code names**: `'MySub'`, `'INTEGER'`.
4. **Avoid exclamation marks**: `Cannot change number of elements in array 'foo'`.
5. **Be specific on type mismatches**: `Type mismatch in DIM initializer for 'c': expected _BYTE, got SINGLE`.
6. **Update regression tests**: Update matching `.err` files in `tests/compile_tests/` whenever modifying diagnostics.

---

## 7. Agent Skills (`.agents/skills/`)

Workflows are codified as executable Agent Skills in `.agents/skills/`:

| Skill | Purpose |
| ----- | ------- |
| **`feature-implementation`** | Step-by-step workflow for implementing new language features, keywords, builtins, and statements across compiler, runtime, and tests. |
| **`test-compiler`** | Run, filter, and debug compile and smoke tests using the native Catch2 test runner (`test_runner`). |
| **`version-bump`** | Bump QBX64 compiler version following Semantic Versioning rules across `version.hpp` and documentation. |
| **`memory-leak-investigation`** | Audit and resolve memory leaks using Valgrind and LLVM sanitizers (`ASan`, `LSan`, `UBSan`). |
| **`format-code`** | Format C++ files (`clang-format`) and BASIC files (`qbc -y`) across the repository. |
| **`release`** | Build, verify, tag, and package production-ready release distributions across platforms. |

---

## 8. Agent Memory & Knowledge Management

- **Historical Learnings Archive**: Deep architectural notes, historical bug postmortems, platform quirks, and lessons learned are preserved in [doc/LEARNINGS.md](doc/LEARNINGS.md).
- **Capturing New Learnings**:
  - When encountering subtle bugs, platform quirks (e.g. MinGW precision, macOS OpenGL flags, Windows socket differences), or core design decisions, **always document them in [doc/LEARNINGS.md](doc/LEARNINGS.md)**.
  - Record day-to-day compiler rules in `src/compiler/AGENTS.md` and runtime rules under [Runtime Foundation](#runtime-foundation).
- **Keeping Root `AGENTS.md` Lean**: The root `AGENTS.md` must stay concise, actionable, and strictly under **16 KiB (16,384 bytes)** to prevent instruction truncation in AI agent contexts.
