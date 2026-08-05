# QBX64 — Agent Instructions

## How to investigate

**Always check `MEMORY.md` first** — it contains the current session state, recent fixes, and active blockers. Read `.github/copilot-instructions.md` next for the full architecture, CLI surface, coding conventions, and build/test commands. `CONVENTIONS.md` and `DESIGN.md` hold supplementary guidance. `AGENTS.md` itself is the entry point for future sessions.

If something is unclear after the instruction files, inspect representative sources: `src/compiler/` for the C++ pipeline, `lib/src/` for runtime, `src/ide/` for BASIC IDE modules.

## Build commands (root Makefile)

```bash
make runtime      # Build libqbx64.a from lib/src/
make compiler     # Build qbc (or qbc.exe)
make ide          # Build qbx64 by compiling src/qbx64.bas with qbc
make all          # runtime + compiler + ide
make test         # runs tests/run_tests.{sh,ps1}
make format       # format-cpp + format-basic
make release      # make clean && make RELEASE=1 all
make clean
```

**Order matters**: `make ide` depends on `qbc` being built first (Makefile enforces this). `make test` also depends on `compiler`.

Release mode: `make RELEASE=1 all` or `make release`.

## Test commands

The test runner auto-detects platform:
- Windows: `tests/run_tests.ps1` (PowerShell)
- Unix: `tests/run_tests.sh` (bash)

Full test suite:
```bash
make test
# or manually:
./tests/run_tests.{sh,ps1}
```

Individual test suites (filter by category):
```bash
./tests/assert.sh ./tests/compile_tests.sh ./qbc arrays
./tests/assert.sh ./tests/compile_tests.sh ./qbc strings
./tests/qbasic_tests.sh ./qbc
./tests/formatter_tests.sh ./qbc
```

Test files live in `tests/compile_tests/<category>/`. Error-test files use `.err` extension. Compiler flags per test use `.flags` files.

## Architecture

Three-layer structure:
1. **Compiler** — `src/compiler/*.hpp` is a **header-only C++20 pipeline** (lexer → preprocessor → parser → semantic analyzer → code generator). No `.cpp` for pipeline code. CLI driver is `src/qbc.cpp`.
2. **Runtime** — `lib/src/*.cpp` builds into `lib/rtl/<arch>/<os>/libqbx64.a`. Layered on Raylib 6.0.
3. **IDE** — `src/qbx64.bas` + `src/ide/*.bi` is BASIC, consuming compiler via `src/compiler/qbc_api.hpp` / `qbc_api.bi` C API.

The milestone gate: `./qbc src/qbx64.bas -o qbx64` must compile the IDE itself.

### Runtime source layout

- Every BASIC statement and runtime function lives in its own `lib/src/qbx_*.cpp` file.
- Class methods are split similarly (e.g. `QBC::Graphics::Line` is in `lib/src/qbx_line.cpp`).
- Shared class state lives in a core file and, where needed, an internal header. Example: `qbx_graphics.cpp` owns `Graphics` static members and `GraphicsInternal` state; `qbx_graphics_internal.hpp` exposes Raylib resources to the per-method `.cpp` files without leaking them into `qbx_graphics.hpp`.
- The `Makefile` uses `wildcard lib/src/*.cpp`, so new `qbx_*.cpp` modules are compiled automatically.
- Raylib is used for graphics, base64/codec, compression, and logging. Standard C/C++20 is used for everything else. Avoid OS-specific code and assembly in runtime modules.

## What to modify / what not to

- **Modify freely**: `src/`, `lib/src/`, `inc/`, `tests/`, `.github/`, root `Makefile`
- **DO NOT modify**: `og/` — read-only legacy reference (old compilers, QB64-PE, reference implementation). Study for behavior, never copy code verbatim.
- **Update `.github/copilot-instructions.md`** when architecture or workflow changes.

## Gold reference

Before implementing any language/compiler/runtime feature:
1. Check `og/qb64pe/internal/help` for QB64-PE docs
2. Run `og/qb64pe/qb64pe -x -w` on test programs for observed behavior
3. Consult `og/qbc/` for implementation patterns (rewrite cleanly, don't copy)

## Key constraints agents miss

- **C++**: No `using namespace std;` or `using` keyword. Always fully qualified (`std::string`, `QBC::String`).
- **C++ types**: Always use `<cstdint>` fixed-width types (`int32_t`, `uint64_t`). Never `int`, `long`, `short`.
- **OS detection**: C++ uses `__APPLE__` → `__linux__` → `_WIN32` in order. BASIC uses `$IF` with `MACOSX` → `LINUX` → `WINDOWS`.
- **No subprocesses**: No `system()`, `popen()`, or `uname` in compiler/runtime. Use Raylib or standard libraries.
- **No `ON ERROR`** in compiler/IDE code. Use `_FILEEXISTS`, `_DIREXISTS`, etc.
- **Logging**: Use Raylib `TraceLog` in C++.
- **Generated code naming**: `VAR_<CPPTYPE>_name` (e.g. `VAR_INT32_i`, `VAR_STRING_s`) to disambiguate BASIC type-suffix variables.
- **BASIC**: Use `_ANDALSO` and `_ORELSE` for short-circuit logic. Resolve paths against `_STARTDIR$`.

## Formatting

```bash
make format-cpp    # clang-format on src/ lib/src/
make format-basic  # qbc formatter on src/ inc/
```

`make format` runs both.

## Recent state (check MEMORY.md for latest)

- Compiler pipeline and CLI are functional. `make compiler` and `make runtime` work.
- `make ide` is now passing — `./qbc src/qbx64.bas -o qbx64` compiles the IDE.
- Runtime library (`lib/src/`) has been reorganized into per-function / per-statement `.cpp` modules.
- See `MEMORY.md` for current blockers and low-hanging fruit.
