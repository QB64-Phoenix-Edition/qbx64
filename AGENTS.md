# QBX64 — Agent Instructions

This file is the single entry point for working on the QBX64 compiler, runtime, IDE, and test suite. It replaces the older `DESIGN.md` and `CONVENTIONS.md`.

## Start here

1. **`MEMORY.md`** — current session state, recent fixes, and active blockers.
2. **`AGENTS.md`** — this file: architecture, conventions, build/test commands, and reference workflow.
3. **`TODO.txt`** — project-completion backlog of unimplemented metacommands, statements, and functions. Work through `*` items top-to-bottom unless a different item is requested.
4. **`doc/extensions/*.md`** — detailed notes on QBX64-specific language extensions (features that are not in the latest QB64-PE release or that have QBX64-specific behavior) and their current limitations.
5. **Source orientation:**
   - `src/compiler/*.hpp` — header-only C++20 compiler pipeline.
   - `lib/src/*.cpp` — runtime library built into `libqbx64.a`.
   - `src/ide/*.bi` — BASIC IDE modules.

## Strategic Goals

- **Primary compatibility target:** the latest QB64-PE release (v4.6.0 as of this writing).
- **Secondary target:** PDS 7.1 / VBDOS 1.0 features are added as QBX64 language extensions using the QB64-PE `_`-prefixed naming convention (for example, `ON _LOCAL ERROR` from PDS 7.1 `ON LOCAL ERROR`).
- **Legacy baseline:** QBasic 1.1 / QuickBASIC 4.5 semantics are preserved where they do not conflict with the primary target.
- **Toolchains:** GCC and Clang; `gnu++20` minimum.
- **Platforms:** Windows, macOS, Linux; x86-64 and ARM64.
- **Runtime foundation:** Raylib 6.0, standard C/C++20 libraries.
- **Milestone gate:** `./qbc src/qbx64.bas -o qbx64` must produce a working IDE binary.

## Repository Layout

| Path | Contents |
| ------ | ---------- |
| `src/qbc.cpp` | Standalone CLI compiler driver. |
| `src/qbx64.bas` | BASIC IDE entry point. |
| `src/compiler/*.hpp` | Header-only C++20 compiler pipeline. |
| `src/ide/*.bi` | BASIC IDE modules. |
| `lib/external/raylib/` | Raylib 6.0 headers and prebuilt static libraries. |
| `lib/src/*.cpp` | Runtime source compiled into `lib/rtl/<arch>/<os>/libqbx64.a`. |
| `inc/` | BASIC headers (`.bi`), including `inc/internal/`. |
| `tests/compile_tests/` | Feature/regression tests. |
| `tests/qbasic_testcases/` | Legacy BASIC smoke tests. |
| `tests/formatter_tests.sh` | Binary BASIC format decoder tests. |
| `og/` | Read-only legacy reference compilers and help docs. |
| `doc/extensions/` | QBX64-specific language extension and deviation notes. |
| `Makefile` | Root build orchestration. |

## Compiler Architecture

The compiler in `src/compiler/*.hpp` is a **header-only C++20 pipeline** so it can be embedded into the BASIC IDE through the public C API. Only `src/qbc.cpp` is the standalone CLI driver.

| Stage | File | Responsibility |
| ------- | ------ | ---------------- |
| Version | `version.hpp` | Version constants (currently `0.2.0`). |
| Utilities | `util.hpp` | String/file helpers with no compiler dependencies. |
| Source | `source_location.hpp` / `source_reader.hpp` | Locations and source reading, including tokenized/binary QB format decoding. |
| Lexer | `token.hpp` / `lexer.hpp` | Token types and hand-rolled lexer. |
| Preprocessor | `preprocessor.hpp` | `$IF`, `$INCLUDE`, `$LET`, metacommands, source format detection. |
| Diagnostics | `diagnostics.hpp` | `Diagnostic` and `DiagnosticSink`. |
| AST | `ast.hpp` | `Expr`/`Stmt` hierarchy with `TypeRef` annotations. |
| Parser | `parser.hpp` | Recursive-descent parser. |
| Symbols | `symbol_table.hpp` | `SymbolTable`, `Symbol`, `Scope`. |
| Types | `type_system.hpp` | `TypeSystem`, `TypeInfo`, user types, default-type table. |
| Analysis | `semantic_analyzer.hpp` | Symbol resolution, type checking, constant folding, diagnostics. |
| Codegen | `code_generator.hpp` | C++20 source emission targeting `libqbx64.a`. |
| Format | `formatter.hpp` | BASIC pretty-printer (currently a passthrough). |
| Top-level | `compiler.hpp` | `Compiler` pipeline orchestration. |
| C API | `qbc_api.hpp` / `qbc_api.bi` | C API and matching `DECLARE LIBRARY` bindings. |

### Public C API

`src/compiler/qbc_api.hpp` is a header-only C++ API: it exposes the internal `QBC::Api*` helpers used by the `qbc` CLI and the public `QBC::*` wrappers consumed by the IDE. When the IDE is compiled, `DECLARE LIBRARY` for `qbc_api` causes `src/compiler/qbc_api.hpp` to be `#include`d, embedding the whole compiler pipeline into the IDE. The public `DECLARE LIBRARY` bindings live in `src/compiler/qbc_api.bi` and use `ALIAS "QBC::..."`.

### CLI Driver

`src/qbc.cpp` builds `QBC::CompilerOptions` and calls `Compiler::CompileFile`, then `Compiler::CompileGeneratedCpp` to link `libqbx64.a` and `libraylib.a` into a native executable.

Supported switches include `-x`/`-c`, `-e`, `-w`, `-q`, `-m`, `-y`, `-k`, `-z`/`-z0`/`-z1`, `-o`, `-f:<name>=<value>`, `-h`, `-v`, and `--help`.

### Type Mapping

| BASIC | C++ | Notes |
| ------- | ----- | ------- |
| `INTEGER` / `%` | `int16_t` | |
| `LONG` / `&` | `int32_t` | |
| `_INTEGER64` / `&&` | `int64_t` | |
| `SINGLE` / `!` | `float` | Default numeric type. |
| `DOUBLE` / `#` | `double` | |
| `_FLOAT` | `long double` | |
| `STRING` / `$` | `QBX::DString` | Variable-length string. |
| `_BYTE` / `%%` | `int8_t` | |
| `_UNSIGNED ...` | `uintN_t` | Applies to byte/integer/long/integer64/offset. |
| `_OFFSET` | `intptr_t` | |
| `_BIT` | `QBX::SBit<N>` / `QBX::UBit<N>` | |
| `TYPE ... END TYPE` | `struct` | |
| Arrays | `std::array` / `std::vector` | Fixed arrays use nested `std::array`; dynamic arrays use `std::vector` with `__lb_*` / `__sz_*` companions. |

## Runtime Architecture

`lib/src/` builds into `lib/rtl/<arch>/<os>/libqbx64.a`, layered on Raylib 6.0 and standard C++20.

- Every BASIC statement/function lives in its own `lib/src/qbx_*.cpp` file.
- Class methods are split the same way; shared state lives in a core file and, where needed, an internal header (e.g. `qbx_graphics.cpp` owns `Graphics` statics; `qbx_graphics_internal.hpp` exposes Raylib resources to per-method `.cpp` files without leaking them into the public `qbx_graphics.hpp`).
- The `Makefile` uses `wildcard lib/src/*.cpp`, so new `qbx_*.cpp` modules are compiled automatically.
- Use Raylib for graphics, base64/codec, compression, and logging; standard C/C++20 for everything else.
- **No assembly language** anywhere in the project (runtime, compiler, or IDE). Third-party vendored dependencies must be header-only or prebuilt libraries; inline assembly in vendored code is only acceptable if it is not compiled by QBX64.
- **Dependency/API layer preference** (use the earliest applicable option; do not skip layers without justification):
  1. **C++20 standard library** (`<algorithm>`, `<filesystem>`, `<chrono>`, `<thread>`, `<mutex>`, `<charconv>`, etc.).
  2. **C standard library** (`<cstdio>`, `<cstdlib>`, `<cstring>`, `<cmath>`, `<ctime>`, etc.).
  3. **Common POSIX APIs** that are available on Linux, macOS, and Windows via the LLVM-MinGW Clang toolchain (e.g. `stat`-style functions, directory iteration helpers, `localtime_r`, `setenv`/`unsetenv`, `dlopen`/`dlsym` if the chosen toolchain provides `dlfcn.h`).
  4. **Raylib 6.0** and its bundled modules (`raymath.h`, `rlgl.h`) for graphics, windowing, input, audio, image codec, compression, base64, and logging.
  5. **Compiler-provided intrinsics** that are common to both GCC and Clang (e.g. `__builtin_clz`, `__builtin_ctz`, `__builtin_popcount`, `__builtin_bswap`). Microsoft-specific intrinsics or inline assembly are not allowed.
  6. **`mongoose` or `cpp-httplib`** — choose one networking library and remove the other; it should only be introduced when networking support is actively being built. Do not keep both vendored simultaneously.
  7. **OS-specific APIs** only as a last resort (e.g. Windows `SetConsoleMode`/`ReadConsoleInput`, POSIX `termios`/`ioctl`). If an OS-specific API is used, provide equivalent implementations for **Linux, macOS, and Windows**. Isolate OS-specific code in separate files or `#ifdef` blocks with a clear fallback.
- Avoid OS-specific code and assembly in runtime modules unless isolated with cross-platform equivalents.
- **Threading model:** the generated BASIC program (`qbx_main`) runs on a child thread. The process entry thread owns the Raylib window/context and runs a `MainLoop` that processes a command queue. Any Raylib window/graphics call (`InitWindow`, `CloseWindow`, `BeginDrawing`, `EndDrawing`, etc.) is marshaled to the main thread via `QBX::MainLoop::RunOnMainThread()`. This matches GLFW/Raylib's single-thread requirement and lets `SCREEN`/`SYSTEM`/`_DISPLAY` work correctly on all platforms.

Core subsystems:

| File(s) | Responsibility |
| --------- | ---------------- |
| `qbx.hpp` / `qbx.cpp` | Core globals, `_MEM` block type, `DataStore` for `DATA`/`READ`/`RESTORE`, and the process `main()` that spawns `qbx_main` on a child thread. |
| `qbx_mainloop.*` | Main-thread command queue and `RunOnMainThread()` dispatcher; Raylib window/graphics calls are routed through this. |
| `qbx_input_state.*` | `QBX::InputState` polled input and `QBX::Input` wrappers (`MouseX`, `KeyHit`, `Inkey`, etc.). |
| `qbx_graphics.*` / per-method files | Raylib graphics: `SCREEN`, `CLS`, `PSET`, `LINE`, `CIRCLE`, `_DISPLAY`, `_NEWIMAGE`, etc. |
| `qbx_math.hpp` | `QBX::Math` builtins (`Sin`, `Cos`, `Sqrt`, `Abs`, `Sgn`, `Int`, `CInt`, `CLng`, etc.). |
| `qbx_string.*` / `qbx_format.hpp` | `QBX::DString`, `QBX::String` (`Space`, `Chr`, `Asc`, `Compare`), `QBX::Format` (`PrintUsing*`). |
| `qbx_clock.hpp` | `QBX::Clock` (`Date`, `Time`, `Timer`). |
| `qbx_error.hpp` | `QBX::Error` numbers and singleton error state (`Raise`, `Number`, `Line`, `Message`, etc.). |
| `qbx_console.*` / `qbx_console_terminal.cpp` / `qbx_console_terminal_win.cpp` | Console/terminal routing: `QBX::Console` text output, `CLS`, `LOCATE`, `COLOR`, `WIDTH`, `INPUT`/`LINE INPUT`, `INKEY$`, size queries. The POSIX terminal backend uses termios/SIGWINCH/poll with ANSI escape codes; the Windows terminal backend implements input, cursor positioning, and visibility. `$CONSOLE:ONLY` programs run without a Raylib window. |
| `qbx_array.hpp` / `qbx_array_check.cpp` | `QBX::Array` bounds-check helper. |
| `qbx_memory.hpp` / `qbx_memimage.cpp` | `_MEMIMAGE` runtime helper (`QBX::Memory::ImageBlock`). Other `_MEM`/`_MEMGET`/`_MEMPUT`/`_MEMCOPY`/`_MEMFILL` operations are currently inlined by the code generator. |
| `qbx_filesystem.*` | `QBX::FileSystem` (`Delete` for `KILL`, `FreeFile`). `OPEN`/`CLOSE`/`CHDIR` are emitted inline in the generated C++ (`std::fstream` and `std::filesystem::current_path`). `PUT` (file I/O) and `GET` are currently no-ops; `_FILEEXISTS`/`_DIREXISTS` and directory iteration (`_FILES$`) are wired to `QBX::FileSystem` helpers. |
| `qbx_system.*` | `QBX::System` (`End`, `Command`, `CurrentDirectory`, `StartDirectory`, `OperatingSystem`, `GetEnv`, `SetEnv`). |
| `qbx_codec.*` | `QBX::Codec` (base64, deflate/inflate). |
| `qbx_midi.*` | `QBX::Audio` (`_SNDOPEN`, `_MIDISOUNDBANK`). |

## IDE Architecture

The IDE is written in BASIC (`src/qbx64.bas` + `src/ide/*.bi`) and consumes the compiler through the `qbc_api` C API.

| Module | Responsibility |
| -------- | ---------------- |
| `ide_cli.bi` | CLI parsing and project root resolution. |
| `ide_back.bi` | Compiler API integration (`QBC_CheckSyntax`, `QBC_Format`, `QBC_CompileFileEx`, `QBC_ReadSourceFile`). |
| `ide_buffer.bi` | Editor buffer and text operations. |
| `ide_tui.bi` | Text UI, screen/font handling, and input. |
| `ide_dialog.bi` / `ide_menu.bi` / `ide_menubar.bi` / `ide_wm.bi` | Dialogs, menus, window manager. |
| `ide_state.bi` | IDE state, diagnostics pane, settings. |
| `ide_render.bi` / `ide_input.bi` / `ide_main.bi` | Rendering, input, main loop. |

The IDE can run in compile-only mode (`-x`) and formatter mode (`-y`).

## Build & Test Commands

```bash
make runtime      # Build libqbx64.a from lib/src/
make compiler     # Build qbc (or qbc.exe)
make ide          # Compile src/qbx64.bas with qbc into qbx64
make all          # runtime + compiler + ide
make test         # Run full test suite
make format       # format-cpp + format-basic
make format-cpp   # clang-format on src/ lib/src/
make format-basic # qbc formatter on src/ inc/
make release      # make clean && make RELEASE=1 all
make clean
```

`make ide` depends on `qbc` being built; `make test` depends on `compiler`. Order matters but is enforced by the Makefile.

Release mode: `make RELEASE=1 all` or `make release`.

### Test commands

The runner auto-detects platform:

- Windows: `tests/run_tests.ps1`
- Unix: `tests/run_tests.sh`

Filter by category:

```bash
./tests/assert.sh ./tests/compile_tests.sh ./qbc arrays
./tests/assert.sh ./tests/compile_tests.sh ./qbc strings
./tests/qbasic_tests.sh ./qbc
./tests/formatter_tests.sh ./qbc
```

Test files live in `tests/compile_tests/<category>/`. Error-test files use `.err` extension; per-test compiler flags use `.flags` files.

## Coding Conventions

### General

- **Subprocess spawning is restricted to `QBX::Process` (runtime) and `QBC::Process` (compiler).** Do not call `system()`, `popen()`, `fork()`/`exec*()`/`CreateProcessA`/`ShellExecuteExA` directly, and do not use `uname`. The compiler invokes the host C/C++ toolchain through `QBC::Process::Run`; the runtime executes user `SHELL` commands through `QBX::Process::RunShellCommand` and `OpenShell`. Process-spawning code is inherently OS-specific and should live in `lib/src/qbx_process.*`.
- **No `ON ERROR` in compiler/IDE code.** `ON ERROR GOTO` and `ON ERROR RESUME NEXT` are user-language features only; internal code uses structured checks (`_FILEEXISTS`, `_DIREXISTS`, etc.).
- **C++ standard floor:** `gnu++20`.
- **No `using` keyword.** Do not write `using namespace std;`. Always fully qualify (`std::string`, `QBX::String`).
- **Fixed-width types.** Use `<cstdint>` types directly (`int32_t`, `uint8_t`, `int64_t`). Avoid `int`, `long`, `short`, `unsigned int`.
- **No magic numbers.** Use named constants and typed `enum class` enumerators.  Casts to/from integer should only happen at API/generator boundaries; internal call sites must pass the typed value (e.g., `Error::Raise(Error::Code::IllegalFunctionCall)`, not `Error::Raise(5)`).
- **Logging in C++** uses `TraceLog` from Raylib.
- **OS detection:**
  - C++: `__APPLE__` → `__linux__` → `_WIN32`.
  - BASIC: `MACOSX` → `LINUX` → `WINDOWS` (note `MACOSX` also defines `LINUX`).

### C++ Naming

| Kind | Convention | Example |
| ------ | ------------ | --------- |
| Types | `CamelCase` | `CodeGenerator`, `AstNode` |
| Functions | `CamelCase` | `ProcessFile()`, `Match()` |
| Variables | `camelCase` | `current`, `tok` |
| `constexpr` constants | `CamelCase` | `MaxDepth` |
| Non-`constexpr` `const` locals | `camelBack` | `maxRetries` |
| Global non-static constants | `camelBack` with `g_` | `g_maxDepth` |
| Preprocessor macros | `UPPER_SNAKE_CASE` | |
| Filenames | `snake_case` matching primary class | `semantic_analyzer.hpp` |

### Generated Code Naming

Emitted C++ must preserve BASIC identifier uniqueness:

- Functions — `FUNC_MyFunction`
- Subroutines — `SUB_MySub`
- Types/structs — `TYPE_MyStruct`
- Labels — `LABEL_MyLabel` (emitted by `CodeGenerator::MangleLabel`)
- Variables — `VAR_<CPPTYPE>_name` (e.g. `VAR_INT32_i`, `VAR_STRING_s`, `VAR_FLOAT64_result`)

This disambiguates variables like `i%`, `i&`, `i$` in the same scope.

### Tooling

- Follow `.clang-tidy` and `.clang-format` at the repository root.
- `.clang-tidy` exempts `main` from CamelCase rules. The compiler API uses the real `QBC` namespace (e.g. `QBC::Initialize` bound through `ALIAS "QBC::..."`), while runtime builtins and internal helpers live under `QBX` and follow the `QBX::<Namespace>::CamelCase()` / `QBX::<Class>::Method()` convention.
- Run `make format-cpp` after C++ changes and `make format-basic` after BASIC changes.

### BASIC Conventions

- One namespace per `.bi` file. Exported members use `Namespace_VerbNoun` or `Namespace_TypeName`.
- Private globals use `__Namespace_Internal`.
- Local variables use `lowerCamelCase`.
- Filenames use `snake_case.bi` and start with `$INCLUDEONCE`.
- Type suffixes (`%`, `%%`, `&`, `!`, `#`) are not used in IDE code except where `AS TYPE` is unsupported.
- Prefer `_ANDALSO` and `_ORELSE` for short-circuit boolean logic.
- Resolve project-relative paths against `_STARTDIR$`; walk parent directories to locate the repo root before composing `lib/`, `inc/`, and `tests/` paths.

### Language Semantics

- `DIM` declares variables and may include scalar initializers.
- `REDIM` redimensions an existing dynamic array **and** can declare a new dynamic array if one does not already exist. It does not accept initializers.
- Under `OPTION _EXPLICIT` or the `-e` compiler flag, `REDIM` counts as an array declaration.
- A scalar and an array may share a base name (e.g. `DIM B` and `DIM B(63)` are distinct symbols, and `B = 0` refers to the scalar, not the array). This holds regardless of explicit-declaration mode, but under `OPTION _EXPLICIT` / `-e` the scalar must also be declared or `B = 0` is an error.
- `DIM B%` and `DIM B&(63)` are always distinct variables (the suffix is part of the identity), even under `OPTION _EXPLICIT` / `-e`.
- Array bounds must be declared explicitly in both `DIM` and `REDIM`.
- Fixed-size arrays (`DIM arr(1 TO 10)`) are compile-time bounds checked where possible.
- Dynamic arrays (`DIM arr()`) use `REDIM` at runtime.
- `OPTION BASE 0` and `OPTION BASE 1` are supported and resolved before code generation.

## Language Extensions

`doc/extensions/*.md` documents QBX64-specific language features: extensions that do not exist in the latest QB64-PE release, or features with QBX64-specific behavior/deviations. Standard QB64-PE features (`_CAST`, `_IIF`, `_NEGATE`, `_ANDALSO`/`_ORELSE`, `REDIM`, `OPTION _EXPLICIT`/`_EXPLICITARRAY`, extended suffixes, etc.) are supported but are not duplicated in `doc/extensions/` because they are already documented in `og/qb64pe/internal/help`.

QBX64 brings in selected PDS 7.1 / VBDOS 1.0 features as extensions using the QB64-PE `_`-prefixed naming convention. For example, PDS 7.1 `ON LOCAL ERROR` becomes `ON _LOCAL ERROR`.

| Feature | Status | Notes |
| --------- | -------- | ------- |
| `ON ERROR` extensions | Implemented | `ON ERROR RESUME NEXT`, `ON _LOCAL ERROR GOTO`, `ON _LOCAL ERROR RESUME NEXT`; portable switch-dispatch resume. `ON _LOCAL ERROR` is the `_`-prefixed form of PDS 7.1 / VBDOS `ON LOCAL ERROR`. |
| `DIM` inline init | Implemented | `DIM i AS INTEGER = 20`, `DIM AS SINGLE x = 1, y = 2`, fixed-string init. Array initializer syntax not yet supported. |
| `CONST AS <type>` | Implemented | `CONST x AS LONG = 5` and `CONST AS LONG x = 1, y = 2`. QB64-PE `CONST` only supports suffix typing and inferred types. |
| Long identifiers | Implemented | QBX64 has no 40-character identifier limit. QB64-PE rejects names longer than 40 characters. |
| `FUNCTION ... AS <type>` | Implemented | `FUNCTION name [(params)] [BYREF|BYVAL] AS <type>` return-type declarations, including UDT returns. QB64-PE requires a type suffix on the function name. |
| Procedure parameter modifiers / default arguments | Implemented | `BYVAL`/`BYREF` modes and default values in `SUB`/`FUNCTION` parameter lists. QB64-PE does not support `BYVAL`/`BYREF` in user procedures or default arguments. See [procedure-parameter-modifiers.md](doc/extensions/procedure-parameter-modifiers.md). |
| `CALL` on `FUNCTION` / `DEF FN` | Implemented | `CALL` can invoke a user-defined `FUNCTION` or `DEF FN` while discarding the return value. Bare function calls at statement level are rejected, matching QB64-PE. See [call-function-discard-return.md](doc/extensions/call-function-discard-return.md). |
| `value AS <type>` cast | Implemented | Expression-level numeric cast: `x = 5 AS LONG`, `_MEMFILL ..., 0 AS INTEGER`. QB64-PE requires `_CAST`. |
|| `DEF FN` | Implemented | Legacy QuickBASIC/PDS single-line and multi-line function definitions. Parameters are BYVAL, no recursion, name must start with `FN`. See [def-fn.md](doc/extensions/def-fn.md). |
| `DECLARE SUB/FUNCTION` | Implemented | Procedural declarations recorded as external symbols with `AS <type>` return, `ALIAS`, `LIBRARY`, `STATIC`/`DYNAMIC`/`CUSTOMTYPE`, and `CDECL` clauses. `DECLARE LIBRARY` generates cross-platform runtime loading (`LoadLibraryA`/`GetProcAddress` on Windows, `dlopen`/`dlsym` on POSIX) and passes static archives to the linker. |
| Metacommands | Mostly implemented | Standard QB64-PE metacommands are accepted; this extension page focuses on QBX64-specific `$USELIBRARY` resolution and the `$FORMAT` compiler-service hook. |

See the individual `doc/extensions/*.md` files for examples, current boundaries, and related tests.

## Dependency Audit & Remediation Plan

The hierarchy in **Runtime Architecture** was checked against the current source tree. Findings and planned fixes:

### Compliant areas

- **No assembly in `lib/src/` or `src/`**. `og/` contains third-party legacy assembly that is **not compiled** by QBX64 and is governed by the "Do not modify or depend on at build time" rule.
- **C++20 standard library is the default** for compiler and runtime: `std::filesystem` for file/path operations, `std::chrono` for time, `std::thread`/`std::mutex`/`std::condition_variable` for threading, `std::vector`/`std::array` for containers, etc.
- **C standard library** for basic I/O (`<cstdio>`, `<iostream>`), string conversion, and math (`<cmath>`).
- **Raylib 6.0** is used only for graphics, windowing, input, image codec, base64, deflate/inflate, and logging, matching the allowed layer.
- **OS-specific terminal code** is isolated in `qbx_console_terminal.cpp` (POSIX) and `qbx_console_terminal_win.cpp` (Windows) and provides equivalent functionality on the two platforms.
- **Environment-variable helpers** (`qbx_environ.cpp`) provide POSIX (`setenv`/`unsetenv`) and Windows (`_putenv_s`) equivalents.
- **Date/time helpers** (`qbx_date.cpp`, `qbx_time.cpp`) provide `localtime_r` (POSIX) and `localtime_s` (Windows/C11) equivalents.

### Completed remediation

1. **`lib/raylib` moved to `lib/external/raylib`.**
   - Runtime includes, `src/compiler/compiler.hpp` repo-root detection, linker/include paths, and `AGENTS.md` repository layout now point to `lib/external/raylib`.

2. **`src/compiler/code_generator.hpp` — generated `DECLARE LIBRARY` code is now cross-platform.**
   - Generated preamble conditionally includes `<windows.h>` (with `NOMINMAX` / `WIN32_LEAN_AND_MEAN`) or `<dlfcn.h>`.
   - `emitLoader` generates `#if defined(_WIN32)` / `#else` code: Windows uses `LoadLibraryA` / `GetModuleHandleA`; POSIX keeps `dlopen`.
   - Symbol lookup uses `GetProcAddress` on Windows and `dlsym` on POSIX, both preserving the user-supplied alias/original casing.
   - Library paths are escaped with `EscapeCppStringLiteral`.

3. **`lib/src/qbx_process.hpp` / `src/compiler/process.hpp` added for cross-platform process spawning.**
   - `QBX::Process::Run` lives in `lib/src/qbx_process.hpp` and is used by both the runtime and the compiler. POSIX uses `posix_spawnp`/`waitpid`; Windows uses `CreateProcessA` with `EscapeWinArg` quoting.
   - `QBC::Process::Run` in `src/compiler/process.hpp` is a thin wrapper around `QBX::Process::Run`; `src/compiler/compiler.hpp` routes `windres` and final native-compile invocations through it.
   - Runtime `SHELL` / `_SHELLHIDE` / `SHELL _DONTWAIT` / `SHELL _HIDE` are wired through `QBX::Process::RunShellCommand` and `OpenShell`.

4. **`lib/src/qbx_console_terminal_win.cpp` cursor control implemented.**
   - `Console::TerminalSetCursor` uses `GetStdHandle` + `SetConsoleCursorPosition` (clamped to console buffer size).
   - `Console::TerminalSetCursorVisible` uses `GetConsoleCursorInfo` / `SetConsoleCursorInfo`.

### Remaining items

- **`lib/external/` contains both `mongoose` and `cpp-httplib` simultaneously.**
  - The hierarchy says choose **one** networking library and remove the other.
  - Neither is currently used by `lib/src` or `src/`. Per project direction both are kept for now in `lib/external/` pending a networking design decision.

- **`og/` reference tree contains assembly and OS-specific code.**
  - This is acceptable under the "read-only legacy reference" rule, but it should never be copied or compiled directly into QBX64. Any patterns ported from `og/` must be rewritten using the hierarchy above.

### Ongoing policy

- New runtime modules must start with the top layers (C++20, C stdlib) and only drop to Raylib, intrinsics, or OS-specific APIs when no standard alternative exists.
- Any new OS-specific code must ship with equivalent Linux, macOS, and Windows implementations in the same PR.
- `make all` and `make test` must pass on the primary development host after each remediation step; Windows/LLVM-MinGW cross-compilation should be spot-checked before declaring the issue closed.

## What to Modify / What Not To

- **Modify freely:** `src/`, `lib/src/`, `inc/`, `tests/`, `.github/`, root `Makefile`, `AGENTS.md`, `MEMORY.md`.
- **Do not modify or depend on at build time:** `og/` — read-only legacy reference (QB64-PE, old compilers). Study for behavior; never copy code verbatim. If a file under `og/` is needed by the build (headers, font data, etc.), copy it into `src/`, `lib/src/`, `inc/`, or `tests/` and reference the copy, because `og/` will be removed once the project stabilizes.
- Update `AGENTS.md` and `MEMORY.md` when architecture, workflows, or conventions change.

## Gold Reference Workflow

Before implementing or changing language/compiler/runtime behavior:

1. Check `og/qb64pe/internal/help` for QB64-PE docs.
2. Run `og/qb64pe/qb64pe -x -w` on test programs for observed behavior.
3. Consult `og/qbc/` for implementation patterns, then rewrite cleanly.
4. Review the relevant `doc/extensions/*.md` page for QBX64 status and boundaries.

## Current State

- Compiler pipeline and CLI are functional. `make compiler`, `make runtime`, and `make ide` work.
- `make ide` is passing — `./qbc src/qbx64.bas -o qbx64` compiles the IDE.
- Runtime library is organized into per-function / per-statement `.cpp` modules.
- **Main-thread graphics model is in place:** `qbx.cpp` defines `main()`, which runs `qbx_main` on a child thread and keeps the Raylib window/context on the original main thread. `QBX::MainLoop::RunOnMainThread()` marshals `InitWindow`, `CloseWindow`, `BeginDrawing`/`EndDrawing`, and other window calls to the main thread, satisfying Raylib/GLFW's single-thread requirement.
- **CPU shadow buffer -> GPU present path is in place:** `Graphics::Present()` uploads the active destination `Image` to a `Texture2D` and draws it; `Graphics::PrintText()` now renders into the CPU `Image` with `ImageDrawText()`. `PSET`/`LINE`/`CIRCLE`/`PrintText` output should now be visible.
- **Main-thread input polling is in place:** `QBX::InputState` is polled by the main loop and `INKEY$`, `_KEYHIT`, `_KEYDOWN`, `_MOUSEX`, `_MOUSEY`, `_MOUSEBUTTON`, and `_MOUSEWHEEL` are wired to the polled state.
- `rotations/test` and `colors/test` (including `colors/color_with_dest`) now pass after fixes to `_ROL`/`_ROR`, `_BIN$`, `_RGB32`/`_RGBA32`/`_HSB32`/`_HSBA32`/`_HUE32`/`_SATURATION32`/`_BRIGHTNESS32`, unsigned integer literal constant evaluation, `COLOR` omitted-argument parsing, and `_DEST`/`_SOURCE` function codegen.
- The formatter is a passthrough and `formatter_tests` mostly fail.
- `qbasic` legacy suite is now at 130/144 passes. Recent fixes resolved dynamic array parameter bounds (`std::span` signatures, multi-dimensional companion variables, BYREF temporaries, mangled-name array matching, and flat `std::span` generation for multi-dimensional fixed array callers) and a plain-text Ctrl-Z EOF fix for `gor64`, `nib64`, `ripples`, `shoot`, `arqanoid`, `3dsviewer`, `jpegmake`, `arcdemo`, and many other array-heavy or legacy programs. Remaining failures are 14, mostly parser/graphics-extension issues (`3d_model_viewer`, `simple_example`, `ssimpire`, `su2t`, `usersubs`, `rug`, `darpong`, `mooncr`, `animax`, `axgfx`, `djsok`, `mclock`, `mzupd2`, `temple`).
- `$CONSOLE`/`$CONSOLE:ONLY` support is in place with a POSIX terminal backend and a Windows input/cursor backend; the `glut` compile/run tests pass 17/17 under `xvfb-run`.
- The project targets `-std=gnu++20`; generated code and the compiler/runtime must not depend on C++23 features.
- See `MEMORY.md` for current blockers and low-hanging fruit.
