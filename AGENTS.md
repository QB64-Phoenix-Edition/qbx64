# QBX64 — Agent Instructions

QBX64 is a self-contained, multi-platform QuickBASIC 4.5 and QB64-PE compatible compiler, runtime, and IDE targeting C++20 (`gnu++20`).

---

## 1. Quickstart: Build & Test Commands

Always verify that commands run cleanly before and after making changes.

```bash
make runtime      # Build lib/libqbx64.a from src/runtime/
make compiler     # Build qbc (standalone CLI driver)
make ide          # Compile src/qbx64.bas with qbc -> qbx64 (milestone gate)
make all          # runtime + compiler + ide
make test         # Run full test suite with native test_runner
make test ARGS="[arrays]"         # Run a single test category
make test ARGS="[strings],[math]" # Run multiple test categories
make format       # Format C++ (clang-format) and BASIC (qbc -y)
make release      # Clean and build with RELEASE=1 optimizations
make clean        # Remove all intermediate objects and build outputs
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

---

## 2. Strategic Goals & Compatibility Targets

- **Primary Compatibility**: Microsoft QuickBASIC 4.5.
- **Modern Baseline**: Latest QB64-PE release (v4.7.0).
- **Secondary Targets**: PDS 7.1 / VBDOS 1.0 (`ON LOCAL ERROR`, `LOCAL`, `CALLS`, `ON SIGNAL`, `ON UEVENT`, `_`-prefixed extensions).
- **Toolchains**: Clang hard requirement (LLVM-MinGW for Windows, Apple Clang for macOS, standard Clang for Linux); C++20 (`gnu++20`) minimum.
- **Platforms**: Windows, macOS, Linux on both x86-64 and ARM64.
- **Zero Third-Party Runtime Dependencies**: Self-contained C++20 runtime using native OS APIs (Win32, Cocoa, X11, winmm, ALSA, AudioQueue) and standard libraries.
- **Milestone Gate**: `./qbc src/qbx64.bas -o qbx64` successfully generates a working IDE binary.

---

## 3. Repository Layout & Location Scoping

Specific subsystem instructions are maintained in directory-scoped `AGENTS.md` files:

| Subsystem | Path | Scoped Instructions | Responsibilities |
| --------- | ---- | ------------------- | ---------------- |
| **Compiler** | `src/compiler/` | [src/compiler/AGENTS.md](src/compiler/AGENTS.md) | Header-only C++20 pipeline: lexer, parser, semantic analyzer, codegen, C API. |
| **Runtime** | `src/runtime/` | [src/runtime/AGENTS.md](src/runtime/AGENTS.md) | Self-contained C++20 runtime library (`lib/libqbx64.a`): graphics, audio, console, OS. |
| **IDE** | `src/ide/`, `src/qbx64.bas` | [src/ide/AGENTS.md](src/ide/AGENTS.md) | Modular interactive BASIC IDE (`.bi` files) consuming the compiler via C API. |
| **Driver** | `src/qbc.cpp` | Root `AGENTS.md` | Standalone CLI driver orchestrating multi-TU compilation and linking. |
| **Headers** | `inc/` | — | BASIC standard header files (`.bi`). |
| **Tests** | `tests/` | — | Catch2 runner (`tests/catch2/`), compile tests, legacy smoke tests. |
| **Docs** | `doc/` | [doc/LEARNINGS.md](doc/LEARNINGS.md) | Language extension notes, reference docs, and architectural learnings archive. |

---

## 4. Subsystem Architecture Overview

### Compiler Pipeline (`src/compiler/`)
Detailed guide: [src/compiler/AGENTS.md](src/compiler/AGENTS.md)

- **Header-Only C++20 Pipeline**: Single source of truth for types, diagnostics, and code emission.
- **CLI Switches**: `-x` (executable, default), `-c` (compile only), `-o <out>`, `-e` (`OPTION _EXPLICIT`), `-w` (warnings), `-q` (quiet), `-m` (monochrome), `-y` (format source), `-k` (syntax check), `-z`/`-z0` (C++ only), `-z1` (keep C++), `-f:<key>=<val>`.
- **Strict Procedure Dichotomy**: Procedures returning values are strictly `FUNCTION`s; statement calls without receiving the return value are rejected unless invoked via `CALL[S]` to discard.
- **Reserved Keywords**: All keywords and built-in names are strictly reserved (no exemptions for variables, types, or members).
- **AST Cloning for Global Thunks**: `ON ERROR GOTO` and `ON TIMER GOSUB` duplicate the main module AST in dispatch thunks (`QBC_GlobalErrorDispatch`) to prevent stack corruption during unstructured jumps.
- **Emitted C++**: Functions use `FUNC_Name`, subroutines use `SUB_Name`, types use `TYPE_Name` with fields `mbr_FieldName`, variables use `VAR_<CPPTYPE>_name`. Emitted flush-left (0 leading indentation) for maximum compilation throughput.

### Runtime Foundation (`src/runtime/`)
Detailed guide: [src/runtime/AGENTS.md](src/runtime/AGENTS.md)

- **Dependency Hierarchy**: C++20 stdlib -> C stdlib -> POSIX -> Clang intrinsics -> OS APIs as last resort. No external frameworks (no SDL, raylib, or GLFW). No assembly language.
- **Threading Model**: Compiled BASIC user code runs on a secondary thread (`qbx_main`). Process main thread runs window event loop and OpenGL context. Window and OpenGL calls dispatch via `QBX::MainLoop::RunOnMainThread()`.
- **Process Lifecycle**: `SYSTEM [code]` immediately exits without prompting. `END [code]` prompts for keypress. Tests must use `SYSTEM`.
- **Output**: Test cases must use `_ECHO` to write deterministically to `stdout`.

### BASIC IDE (`src/ide/`)
Detailed guide: [src/ide/AGENTS.md](src/ide/AGENTS.md)

- Pure BASIC codebase structured into modular `.bi` namespaces (`Buffer_*`, `Render_*`, `Tui_*`, `Wm_*`, `Menu_*`).
- Consumes compiler in-process via `src/compiler/qbc_api.bi` (`QBC_CheckSyntax`, `QBC_Format`, `QBC_CompileFileEx`).
- Runs in graphics mode; uses native GUI dialogs (`_MESSAGEBOX`) for interactive prompts.

---

## 5. Coding Conventions

- **Subprocess Spawning**: Restricted exclusively to `QBX::Process` (runtime) and `QBC::Process` (compiler). Never call `system()`, `popen()`, `fork()`, `exec*()`, or `CreateProcess` directly.
- **No `ON ERROR` in Tooling**: Internal compiler and IDE code must use structured checks (`_FILEEXISTS`, `_DIREXISTS`) rather than legacy `ON ERROR`.
- **C++ Standards**:
  - `gnu++20` standard floor.
  - Never use `using namespace std;` — always fully qualify standard types.
  - Use `<cstdint>` fixed-width types (`int32_t`, `uint8_t`, `intptr_t`).
  - No magic numbers: use named constants and typed `enum class` enumerators.
  - No raw keyword string matching for dispatch: use `TokenKind` and the `Builtins` registry.
  - On Windows, always define `NOMINMAX` before including `<windows.h>`.
- **BASIC Conventions**:
  - One namespace per `.bi` file with procedures named `Namespace_VerbNoun`.
  - Use `SELECT CASE AS CONST` on integer constants for jump-table dispatch.
  - Use `CONST` for constants and `DIM SHARED` for module-scoped mutable state.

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
| **`version-bump`** | Bump compiler and IDE versions according to Semantic Versioning across `version.hpp`, documentation, and tests. |
| **`memory-leak-investigation`** | Audit and resolve memory leaks using Valgrind and LLVM sanitizers (`ASan`, `LSan`, `UBSan`). |
| **`format-code`** | Format C++ files (`clang-format`) and BASIC files (`qbc -y`) across the repository. |
| **`release`** | Build, verify, tag, and package production-ready release distributions across platforms. |

---

## 8. Agent Memory & Knowledge Management

- **Historical Learnings Archive**: Deep architectural notes, historical bug postmortems, platform quirks, and lessons learned are preserved in [doc/LEARNINGS.md](doc/LEARNINGS.md).
- **Capturing New Learnings**:
  - When encountering subtle bugs, platform quirks (e.g. MinGW precision, macOS OpenGL flags, Windows socket differences), or core design decisions, **always document them in [doc/LEARNINGS.md](doc/LEARNINGS.md)**.
  - If a rule directly affects day-to-day subsystem editing, add a concise rule to the relevant scoped `AGENTS.md` (`src/compiler/AGENTS.md`, `src/runtime/AGENTS.md`, or `src/ide/AGENTS.md`).
- **Keeping Root `AGENTS.md` Lean**: The root `AGENTS.md` must stay concise, actionable, and strictly under **16 KiB (16,384 bytes)** to prevent instruction truncation in AI agent contexts.
