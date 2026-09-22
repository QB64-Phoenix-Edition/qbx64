# QBX64 — Agent Instructions

This file is the single entry point for working on the QBX64 compiler, runtime, IDE, and test suite. It replaces the older `DESIGN.md` and `CONVENTIONS.md`.

## Start here

1. **`MEMORY.md`** — current session state, recent fixes, and active blockers.
2. **`AGENTS.md`** — this file: architecture, conventions, build/test commands, and reference workflow.
3. **`doc/extensions/*.md`** — detailed notes on QBX64-specific language extensions (features that are not in the latest QB64-PE release or that have QBX64-specific behavior) and their current limitations.
4. **Source orientation:**
   - `src/compiler/*.hpp` — header-only C++20 compiler pipeline.
   - `lib/src/*.cpp` — runtime library built into `libqbx64.a`.
   - `src/ide/*.bi` — BASIC IDE modules.

## Strategic Goals

- **Primary compatibility target:** the latest QB64-PE release (v4.7.0 as of this writing).
- **Secondary target:** PDS 7.1 / VBDOS 1.0 features are added as QBX64 language extensions using the QB64-PE `_`-prefixed naming convention (for example, `ON _LOCAL ERROR` from PDS 7.1 `ON LOCAL ERROR`).
- **Legacy baseline:** QBasic 1.1 / QuickBASIC 4.5 semantics are preserved where they do not conflict with the primary target.
- **Toolchains:** Clang is a hard requirement (LLVM-MinGW for Windows, Apple Clang for macOS, standard Clang for Linux); `gnu++20` minimum.
- **Platforms:** Windows, macOS, Linux; x86-64 and ARM64.
- **Runtime foundation:** C++20 standard library, C standard library, common POSIX APIs, compiler-provided intrinsics, and OS-specific APIs only as a last resort. Legacy third-party libraries are being removed; the runtime will be fully self-contained.
- **Milestone gate:** `./qbc src/qbx64.bas -o qbx64` must produce a working IDE binary.

## Repository Layout

| Path | Contents |
| ------ | ---------- |
| `src/qbc.cpp` | Standalone CLI compiler driver. |
| `src/qbx64.bas` | BASIC IDE entry point. |
| `src/compiler/*.hpp` | Header-only C++20 compiler pipeline. |
| `src/ide/*.bi` | BASIC IDE modules. |
| `lib/src/*.cpp` / `lib/src/<subsystem>/*.cpp` | Runtime source compiled into `lib/libqbx64.a`. Files are grouped by subsystem (`audio`, `network`, `window`, `graphics`, `console`, etc.). |
| `inc/` | BASIC headers (`.bi`), including `inc/internal/`. |
| `tests/compile_tests/` | Feature/regression tests. |
| `tests/qbasic_testcases/` | Legacy BASIC smoke tests. |

| `doc/extensions/` | QBX64-specific language extension and deviation notes. |
| `doc/QB64-PE/` | Latest QB64-PE keyword reference documentation. |
| `doc/MS-BASIC/` | Microsoft QuickBASIC 4.5, PDS 7.1 and VBDOS 1.0 reference documentation. |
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

`src/qbc.cpp` builds `QBC::CompilerOptions` and orchestrates compiling and linking. It supports compiling whole programs or individual modules into native object files (`.o`), and linking mixed inputs (BASIC sources, native C/C++ sources, `.o` objects, and `.a` static archives) into executables.

- Supported switches include:
  - `-x`: Compile to executable (default).
  - `-c`: Compile to object file only (`.o`), skipping linking.
  - `-o <output>`: Specify output filename.
  - `-e`: Enforce explicit variable declaration (`OPTION _EXPLICIT`).
  - `-w`: Show warnings.
  - `-q`: Quiet mode.
  - `-m`: Monochrome output.
  - `-y`: Format BASIC source instead of compiling (`-o` required).
  - `-k`: Syntax-check only.
  - `-z`, `-z0`: Generate C++ only.
  - `-z1`: Compile and keep generated C++.
  - `-f:<name>=<value>`: Advanced compiler/formatter settings.
  - `-h`, `-?`, `--help`: Show usage and options.
  - `-v`, `--version`: Show version.
- Supported `-f:` settings:
  - `-f:MainModule=[true|false]`: Override auto-detection of main module role.
  - `-f:LibraryPath=[dir]`: Add library search path (`-L<dir>`).
  - `-f:OptimizationLevel=[0|1|2|3]`: Set native optimization level (`-O0`..`-O3`).
  - `-f:OptimizeCppProgram=[true|false]`: Enable high-level optimization (`-O2`).
  - `-f:StripDebugSymbols=[true|false]`: Strip debug symbols from executable (`-s`).
  - `-f:EnableLTO=[true|false]`: Enable link-time optimization (`-flto`).
  - `-f:DebugInfo=[true|false]`: Embed C++ debug information (`-g`).
  - `-f:ExtraCppFlags=[string]`: Forward extra flags to the C++ compiler.
  - `-f:ExtraLinkerFlags=[string]`: Forward extra flags to the linker.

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
| Arrays | `std::array` / `QBX::DArray<T>` | Fixed arrays use nested `std::array`; dynamic arrays use `QBX::DArray<T>` (per-dimension lower bounds and sizes). Open `SUB`/`FUNCTION`/`DEF FN` array parameters are passed as `QBX::ArrayView<T>&`; `DECLARE LIBRARY` array parameters are passed as `void*` (`const void*` for `CONST`). |

## Runtime Architecture

`lib/src/` builds into `lib/libqbx64.a`. The runtime is being migrated away from all third-party libraries. Public-domain or MIT-licensed single-file implementations may be internalized under `lib/src/<subsystem>/` when no C++20 standard library, C standard library, POSIX, or OS-level equivalent exists, but external link dependencies (OpenSSL, etc.) are being removed.

- Runtime source is organized under `lib/src/<subsystem>/` (e.g. `audio`, `network`, `window`, `graphics`, `console`, `system`, `filesystem`, `codec`) plus top-level `lib/src/*.cpp` for cross-cutting or small modules. The `Makefile` uses `$(shell find lib/src -name '*.cpp')` so subdirectories are compiled automatically.
- Shared subsystem state lives in a public header (`qbx_<subsystem>.hpp`) and an optional internal header (`qbx_<subsystem>_internal.hpp`) so OS-specific details do not leak into the public runtime API.
- **No assembly language** anywhere in the project (runtime, compiler, or IDE). Inline assembly in vendored code is only acceptable if it is not compiled by QBX64.
- **Dependency/API layer preference** (use the earliest applicable option; do not skip layers without justification):
  1. **C++20 standard library** (`<algorithm>`, `<filesystem>`, `<chrono>`, `<thread>`, `<mutex>`, `<charconv>`, etc.).
  2. **C standard library** (`<cstdio>`, `<cstdlib>`, `<cstring>`, `<cmath>`, `<ctime>`, etc.).
  3. **Common POSIX APIs** that are available on Linux, macOS, and Windows via the LLVM-MinGW Clang toolchain (e.g. `stat`-style functions, directory iteration helpers, `localtime_r`, `setenv`/`unsetenv`, `dlopen`/`dlsym` if the chosen toolchain provides `dlfcn.h`).
  4. **Compiler-provided intrinsics** that are supported by Clang (e.g. `__builtin_clz`, `__builtin_ctz`, `__builtin_popcount`, `__builtin_bswap`). Microsoft-specific intrinsics or inline assembly are not allowed.
  5. **OS-specific APIs** only as a last resort (e.g. Windows `SetConsoleMode`/`ReadConsoleInput`, POSIX `termios`/`ioctl`, X11, Cocoa, Win32 GDI/DirectX/Core Audio/OpenAL). If an OS-specific API is used, provide equivalent implementations for **Linux, macOS, and Windows**. Isolate OS-specific code in separate files or `#ifdef` blocks with a clear fallback. Always ask before committing to a new OS-level dependency.
- **Threading model:** the generated BASIC program (`qbx_main`) runs on a child thread. The process entry thread owns the window/OpenGL context and runs a `MainLoop` that processes a command queue. Any window/graphics/context call must be marshaled to the main thread via `QBX::MainLoop::RunOnMainThread()`.

Core subsystems:

| File(s) | Responsibility |
| --------- | ---------------- |
| `qbx.hpp` / `qbx.cpp` | Core globals, `_MEM` block type, `DataStore` for `DATA`/`READ`/`RESTORE`, and the process `main()` that spawns `qbx_main` on a child thread. |
| `qbx_mainloop.*` | Main-thread command queue and `RunOnMainThread()` dispatcher; window/graphics/context calls are routed through this. |
| `qbx_input_state.*` | `QBX::InputState` polled input and `QBX::Input` wrappers (`MouseX`, `KeyHit`, `Inkey`, `_DEVICES`, `_DEVICEINPUT`, `_AXIS`, `_BUTTON`, etc.). |
| `qbx_graphics.*` / per-method files | Legacy OpenGL + software-rasterized graphics: `SCREEN`, `CLS`, `PSET`, `LINE`, `CIRCLE`, `_DISPLAY`, `_NEWIMAGE`, etc. |
| `qbx_math.hpp` | `QBX::Math` builtins (`Sin`, `Cos`, `Sqrt`, `Abs`, `Sgn`, `Int`, `CInt`, `CLng`, etc.). |
| `qbx_string.*` / `qbx_format.hpp` | `QBX::DString`, `QBX::String` (`Space`, `Chr`, `Asc`, `Compare`), `QBX::Format` (`PrintUsing*`). |
| `qbx_clock.hpp` | `QBX::Clock` (`Date`, `Time`, `Timer`). |
| `qbx_error.hpp` | `QBX::Error` numbers and singleton error state (`Raise`, `Number`, `Line`, `Message`, etc.). |
| `qbx_window.*` / `lib/src/window/` | Native window creation and event loops (Win32, X11, Cocoa). |
| `qbx_console.*` / `qbx_console_terminal.cpp` / `qbx_console_terminal_win.cpp` | Console/terminal routing: `QBX::Console` text output, `CLS`, `LOCATE`, `COLOR`, `WIDTH`, `INPUT`/`LINE INPUT`, `INKEY$`, size queries. The POSIX terminal backend uses termios/SIGWINCH/poll with ANSI escape codes; the Windows terminal backend implements input, cursor positioning, and visibility. `$CONSOLE:ONLY` programs run without a window. |
| `qbx_array.hpp` / `qbx_array_check.cpp` | `QBX::Array` bounds-check helper. |
| `qbx_memory.hpp` / `qbx_memimage.cpp` | `_MEMIMAGE` runtime helper (`QBX::Memory::ImageBlock`). Other `_MEM`/`_MEMGET`/`_MEMPUT`/`_MEMCOPY`/`_MEMFILL` operations are currently inlined by the code generator. |
| `qbx_fileio.*` | `QBX::FileIO` (`OPEN`, `CLOSE`, `PRINT #`, `INPUT #`, `EOF`, `LOF`, `LOC`). File-handle state lives in the runtime so the compiler only emits thin calls. |
| `qbx_filesystem.*` | `QBX::FileSystem` (`KILL`/`Delete`, `CHDIR`/`MKDIR`/`RMDIR`/`NAME`, `FREEFILE`, `_FILEEXISTS`/`_DIREXISTS`, `_FILES$`, `_READFILE$`). All filesystem operations live in the runtime; the compiler does not emit `std::filesystem` code inline. |
| `qbx_system.*` | `QBX::System` (`End`, `Command`, `CurrentDirectory`, `StartDirectory`, `OperatingSystem`, `GetEnv`, `SetEnv`). |
| `qbx_codec.*` | `QBX::Codec` (base64, deflate/inflate, CRC-32, MD5, SHA-1, SHA-256). |
| `qbx_network.*` | `QBX::Network` (`_OPENCLIENT`, `_OPENHOST`, `_OPENCONNECTION`, `_CONNECTED`, `_CONNECTIONADDRESS$`, `_STATUSCODE`, `_ENCODEURL$`, `_DECODEURL$`). TCP/IP uses BSD sockets; HTTP/HTTPS uses libcurl (Linux/macOS) and WinHTTP (Windows). |
| `qbx_gui.cpp` / `qbx_gui_mac.mm` | `QBX::Gui` (`BEEP`, `_NOTIFYPOPUP`, `_MESSAGEBOX`, `_INPUTBOX$`, `_SELECTFOLDERDIALOG$`, `_COLORCHOOSERDIALOG`, `_OPENFILEDIALOG$`, `_SAVEFILEDIALOG$`) backed by native OS dialog APIs (Win32 `comdlg32`/`user32`/`shell32` in `qbx_gui.cpp`, GTK3 in `qbx_gui.cpp`, Cocoa in `qbx_gui_mac.mm`). |
| `qbx_audio.*` / `lib/src/audio/` | `QBX::Audio` (`_SNDOPEN`, `_SNDLEN`, `_SNDNEW`, `_SNDCLOSE`, `_MEMSOUND`, `_MIDISOUNDBANK`) backed by native OS audio output (`winmm` on Windows, ALSA on Linux, `AudioQueue`/`AudioToolbox` on macOS) and single-file decoders for WAV, MP3, Ogg Vorbis, and FLAC. |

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

The IDE is an interactive, graphics-only editor. Batch compilation and formatting are handled by the `qbc` compiler driver.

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
- Unix: `tests/run_tests.ps1`

Filter by category:

```bash
pwsh ./tests/assert.ps1 pwsh ./tests/compile_tests.ps1 ./qbc arrays
pwsh ./tests/assert.ps1 pwsh ./tests/compile_tests.ps1 ./qbc strings
pwsh ./tests/qbasic_tests.ps1 ./qbc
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
- **No raw keyword string literals for dispatch.** Use `TokenKind` checks (or `KeywordName()`) and the `Builtins` registry (`Builtins::Get().Classify` / `Lookup`) so keyword text lives only in `keywords.hpp` and `builtins.hpp`.
- **Logging in C++** uses `QBX::Log` (or `std::fprintf`/`std::cerr` for simple diagnostics) until `QBX::Log` is in place; do not use `TraceLog` or other third-party logging APIs.
- **Memory management.** Prefer C++ standard containers, RAII, and smart pointers (`std::unique_ptr`, `std::shared_ptr`) over raw `malloc`/`calloc`/`realloc`/`free`, `new`/`delete`, and OS-specific allocators. Use raw allocations only when an external API requires it, and wrap them immediately in a RAII guard or smart pointer. See `MEMORY.md` for the full policy.
- **OS detection:
  - C++: `__APPLE__` → `__linux__` → `_WIN32`.
  - BASIC: `MACOSX`/`MAC`/`MACOS`, `LINUX`/`LNX`, or `WIN`/`WINDOWS` is set only for the host OS.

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
- TYPE fields — `mbr_FieldName` (emitted by `CodeGenerator::MangleField`; prevents collisions with C++ keywords and runtime/system header names)
- ENUM members — `val_MemberName` (emitted by `CodeGenerator::MangleEnumMember`; same rationale)
- Labels — `LABEL_MyLabel` (emitted by `CodeGenerator::MangleLabel`)
- Variables — `VAR_<CPPTYPE>_name` (e.g. `VAR_INT32_i`, `VAR_STRING_s`, `VAR_FLOAT64_result`)

This disambiguates variables like `i%`, `i&`, `i$` in the same scope.

> [!NOTE] `MangleField` is only applied to user-defined BASIC `TYPE` struct members. Runtime-internal types (`_MEM`, etc.) have C++ struct fields defined in the runtime headers with exact names and must not be prefixed.

### Tooling

- Follow `.clang-tidy` and `.clang-format` at the repository root.
- `.clang-tidy` exempts `main` from CamelCase rules. The compiler API uses the real `QBC` namespace (e.g., `QBC::Initialize` bound through `ALIAS "QBC::..."`), while runtime builtins and internal helpers live under `QBX` and follow the `QBX::<Namespace>::CamelCase()` / `QBX::<Class>::Method()` convention.
- Run `make format-cpp` after C++ changes and `make format-basic` after BASIC changes.

### BASIC Conventions

- One namespace per `.bi` file. Exported members use `Namespace_VerbNoun` or `Namespace_TypeName`.
- Use fully-qualified `Module_Name` for cross-module calls; short names are acceptable inside the same module.
- Avoid dynamic dispatch in IDE modules; use `SELECT CASE AS CONST` on integer constants for dispatch.
- `ON ERROR` is not permitted in compiler/IDE code, but is valid in user BASIC and runtime tests.
- Use `CONST` for module-level constants and `DIM SHARED` for mutable module state.
- When adding a new metacommand, add it to `preprocessor.hpp` and update `doc/extensions/metacommands.md`.

## Working with the Compiler

### Adding a builtin

1. Add the token kind to `src/compiler/token.hpp` and the keyword text to `src/compiler/keywords.hpp`.
2. Add `BuiltinId` to `src/compiler/builtins.hpp` and map it in the `Builtins` registry.
3. Add semantic checking / return-type resolution to `semantic_analyzer.hpp`.
4. Add code generation to `code_generator.hpp`.
5. Add runtime support in `lib/src/qbx_*.cpp`.
6. Add a compile test in `tests/compile_tests/<category>/`.

### Adding a statement

1. Add AST node in `ast.hpp`.
2. Parse it in `parser.hpp`.
3. Analyze it in `semantic_analyzer.hpp`.
4. Generate C++ in `code_generator.hpp`.
5. Add runtime support and tests.

### Constant folding

`SemanticAnalyzer::EvalConstExpr` folds compile-time arithmetic, comparisons, logical operators, and calls to pure math builtins. Keep it in sync with runtime semantics for integer and floating-point types.

## Working with the Runtime

### Numeric limits

Use `std::numeric_limits` and `QBX::Math` helpers; prefer `constexpr` where possible. Values outside the representable range of the target type should raise `Error::Overflow` rather than wrap.

### Strings

`QBX::DString` is reference-counted? (verify — currently thin `std::string` wrapper). All string builtins return by value and rely on copy elision. Keep string helpers in `qbx_string.hpp` / `qbx_string.cpp` / `qbx_str.cpp`.

### Graphics

Window/OpenGL calls must be dispatched to the main thread through `QBX::MainLoop::RunOnMainThread()`. Console-only programs (`$CONSOLE:ONLY`) skip window/graphics initialization.

### Error handling

Runtime errors use `QBX::Error::Raise(Error::Code, line, file)`. The generated C++ wraps each statement with `QBC_ERROR_CHECK`, which also natively handles lock-free timer event polling. Do not use C++ exceptions for control flow.

## Common Tasks

### Run a single compile test

```bash
./qbc tests/compile_tests/<category>/<test>.bas -o /tmp/<test>
./tmp/<test>
```

### Compile a test with generated C++ kept

```bash
./qbc -z1 tests/compile_tests/<category>/<test>.bas -o /tmp/<test>
# generated source: /tmp/<test>.bas.cpp
```

### Debug a generated program

```bash
./qbc -z1 -f:DebugInfo=true -f:OptimizationLevel=0 -o /tmp/<test> tests/compile_tests/<category>/<test>.bas
clang++ -std=gnu++20 -g -I lib/include -I src/compiler /tmp/<test>.bas.cpp lib/libqbx64.a -o /tmp/<test>
```

### IDE launch

```bash
make all && ./qbx64 tests/compile_tests/<category>/<test>.bas
```

## Miscellany

- Keep `MEMORY.md` updated with blockers and recent decisions.

## Error Message Style

Compiler diagnostic messages (errors and warnings emitted through `DiagnosticSink`) should follow a consistent style:

1. **Mention the offending item.** When the error is about an identifier, type, label, parameter, or array, include its name in single quotes (e.g. `Variable 'x' must be declared (OPTION _EXPLICIT)`, `Unknown type 'foo'`).
2. **Start with a capital letter** and use sentence fragments; do not end with a period.
3. **Quote code names.** Use single quotes around variable/procedure/type names and literal values referenced in the message.
4. **Avoid exclamation marks.** Use plain statements such as `Cannot change the number of elements in array 'foo'`.
5. **Be specific about type mismatches.** When types are available, include the expected and actual type names (`Type mismatch in DIM initializer for 'c': expected _BYTE, got SINGLE`).
6. **BYREF/missing-argument messages name the parameter and the call target.** Examples: `BYREF parameter 'x' requires an assignable argument`, `Missing argument 'n' for call to 'AddOne'`.

When changing a diagnostic, update the matching `.err` test files under `tests/compile_tests/`.
