# QBX64 — Agent Instructions

This file is the single entry point for working on the QBX64 compiler, runtime, IDE, and test suite.

## Start here

1. **`AGENTS.md`** — this file: architecture, conventions, build/test commands, current project state, and key learnings. **Always keep `AGENTS.md` updated** to reflect the current state of the project, and record all new architectural learnings here.
2. **`doc/extensions/*.md`** — detailed notes on QBX64-specific language extensions (features that are not in the latest QB64-PE release or that have QBX64-specific behavior) and their limitations.
3. **Source orientation:**
   - `src/compiler/*.hpp` — header-only C++20 compiler pipeline.
   - `lib/src/*.cpp` — runtime library built into `libqbx64.a`.
   - `src/ide/*.bi` — BASIC IDE modules.

## Strategic Goals

- **Primary compatibility target:** QuickBASIC 4.5; not limited by what QB64-PE supports.
- **Baseline:** latest QB64-PE release (v4.7.0).
- **Secondary target:** PDS 7.1 / VBDOS 1.0 features supported (`ON LOCAL ERROR`, `LOCAL` core keyword, `CALLS`, `_`-prefixed extensions).
- **Toolchains:** Clang hard requirement (LLVM-MinGW for Windows, Apple Clang for macOS, standard Clang for Linux); `gnu++20` minimum.
- **Platforms:** Windows, macOS, Linux; x86-64 and ARM64.
- **Runtime foundation:** C++20 standard library, C standard library, common POSIX APIs, compiler intrinsics, and OS APIs only as last resort. Self-contained runtime without third-party link dependencies.
- **Milestone gate:** `./qbc src/qbx64.bas -o qbx64` produces working IDE binary.

## Repository Layout

| Path | Contents |
| ------ | ---------- |
| `src/qbc.cpp` | Standalone CLI compiler driver. |
| `src/qbx64.bas` | BASIC IDE entry point. |
| `src/compiler/*.hpp` | Header-only C++20 compiler pipeline. |
| `src/ide/*.bi` | BASIC IDE modules. |
| `lib/src/*.cpp` / `lib/src/<subsystem>/*.cpp` | Runtime source compiled into `lib/libqbx64.a` (`audio`, `network`, `window`, `graphics`, `console`, etc.). |
| `inc/` | BASIC headers (`.bi`). |
| `tests/compile_tests/` | Feature/regression tests. |
| `tests/qbasic_testcases/` | Legacy BASIC smoke tests. |
| `doc/extensions/` | QBX64-specific language extension notes. |
| `doc/QB64-PE/` | QB64-PE keyword reference documentation. |
| `doc/MS-BASIC/` | QuickBASIC 4.5, PDS 7.1, VBDOS 1.0 reference documentation. |
| `Makefile` | Root build orchestration. |

## Compiler Architecture

`src/compiler/*.hpp` is a **header-only C++20 pipeline** embedded into the BASIC IDE via the public C API. `src/qbc.cpp` is the standalone CLI driver.

| Stage | File | Responsibility |
| ------- | ------ | ---------------- |
| Version | `version.hpp` | Version constants (`0.2.17`). |
| Utilities | `util.hpp` | String/file helpers with no compiler dependencies. |
| Source | `source_location.hpp` / `source_reader.hpp` | Locations and source reading; tokenized/binary QB format decoding. |
| Lexer | `token.hpp` / `lexer.hpp` | Token types and hand-rolled lexer. |
| Preprocessor | `preprocessor.hpp` | `$IF`, `$INCLUDE`, `$LET`, metacommands, source format detection. Include search falls back to `inc/`. |
| Diagnostics | `diagnostics.hpp` | `Diagnostic` and `DiagnosticSink`. |
| AST | `ast.hpp` | `Expr`/`Stmt` hierarchy with `TypeRef` annotations. |
| Parser | `parser.hpp` | Recursive-descent parser. |
| Symbols | `symbol_table.hpp` | `SymbolTable`, `Symbol`, `Scope`. |
| Types | `type_system.hpp` | `TypeSystem`, `TypeInfo`, user types, default-type table. |
| Analysis | `semantic_analyzer.hpp` | Symbol resolution, type checking, constant folding, diagnostics. |
| Codegen | `code_generator.hpp` | C++20 source emission targeting `libqbx64.a`. |
| Format | `formatter.hpp` | BASIC pretty-printer. |
| Top-level | `compiler.hpp` | `Compiler` pipeline orchestration. |
| C API | `qbc_api.hpp` / `qbc_api.bi` | C API and matching `DECLARE LIBRARY` bindings. |

### Public C API

`src/compiler/qbc_api.hpp` is a header-only C++ API exposing internal `QBC::Api*` helpers for the CLI and public `QBC::*` wrappers consumed by the IDE (`DECLARE LIBRARY` in `src/compiler/qbc_api.bi` with `ALIAS "QBC::..."`).

### CLI Driver

`src/qbc.cpp` builds `QBC::CompilerOptions` and orchestrates compiling and linking whole programs or individual modules (`.o`), and linking mixed inputs (BASIC, C/C++, `.o`, `.a`).

- **Switches:** `-x` (executable, default), `-c` (object file only), `-o <out>`, `-e` (`OPTION _EXPLICIT`), `-w` (warnings), `-q` (quiet), `-m` (monochrome), `-y` (format source), `-k` (syntax check), `-z`/`-z0` (generate C++ only), `-z1` (compile and keep C++), `-f:<key>=<val>`, `-v`, `-h`.
- **Advanced `-f:` settings:** `MainModule=[bool]`, `LibraryPath=[dir]`, `OptimizationLevel=[0..3]`, `OptimizeCppProgram=[bool]`, `StripDebugSymbols=[bool]`, `EnableLTO=[bool]`, `DebugInfo=[bool]`, `ExtraCppFlags=[str]`, `ExtraLinkerFlags=[str]`.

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
| Arrays | `std::array` / `QBX::DArray<T>` | Fixed arrays use `std::array`; dynamic use `QBX::DArray<T>`. Array params: `QBX::ArrayView<T>&` (`void*` in `DECLARE LIBRARY`). |

### Control Flow & Event Dispatch (Thunks / AST Cloning)

Unstructured control flow in legacy BASIC (`ON ERROR GOTO <label>`, `RESUME [NEXT|<label>]`, and `ON TIMER(n) GOSUB <label>`) is implemented via AST cloning:

- Global dispatch thunks (`QBC_GlobalErrorDispatch` and `__qbc_timer_handler_...`) duplicate the entire main-module AST. This avoids C++ stack corruption during unstructured jumps and permits `GOSUB` inside legacy error handlers (e.g. `aklabeth.bas`).
- Procedure-scoped `ON LOCAL ERROR` utilizes local C++ `try...catch` blocks unwinding to local label handlers.

### Multi-Translation-Unit (Multi-TU) & `COMMON`

- The `qbc` CLI supports compiling multiple source files in a single invocation.
- Non-main modules omit the entry loop, and `COMMON [SHARED] [/blockname/]` variables are emitted as C++17 `inline` namespaced variables to share global state across linked modules.

### Procedure Parameter Typing & Declarations

- **`AS ANY` Parameter Refinement**: In `DECLARE SUB/FUNCTION`, `AS ANY` serves as a UDT-scoped forward declaration refined to the concrete UDT at the first call site passing a UDT argument. Primitives/strings produce compile-time errors. Unrefined `ANY` parameters at end-of-TU are rejected by `ValidateProcedureDeclarations`. External `DECLARE LIBRARY` procedures remain unrestricted.
- **Array Qualifiers**: Prefix and postfix `_DYNAMIC` and `_STATIC` array qualifiers are supported across `TYPE`, `DIM [SHARED]`, `STATIC`, and `COMMON` declarations, with statement defaults and per-variable overrides.
- **`_ENUM ... END _ENUM`**: Strongly-typed enumerations with exclusively qualified member access (`Enum.Member`), optional underlying integer storage (`AS <type>`), compile-time constant members, and implicit integer compatibility.
- **First-Class Core Keywords**: `LOCAL`, `BYVAL`, and `CDECL` are reserved core keywords prohibited as user identifiers.
- **`CALL` & `CALLS` Interoperability**: Microsoft QuickBASIC 4.5 / PDS 7.1 `CALLS` statement supported interchangeably with `CALL` across `SUB`s, external libraries, array passing, and discarding `FUNCTION`/`DEF FN` return values. Both statements strictly require parenthesized argument lists (`CALL[S] name(args)`) when arguments are present, while bare invocations (`CALL[S] name`) omit parentheses.
- **`CDECL` Procedure Linkage**: Microsoft QuickBASIC 4.5 / PDS 7.1 `CDECL` keyword supported across standalone `DECLARE SUB/FUNCTION` and `DECLARE LIBRARY` blocks. Under the **Strict Dichotomy** model, `CDECL` explicitly designates **C language linkage** (`extern "C"`, unmangled symbols), while omitting `CDECL` on external declarations produces **C++ linkage** (mangled symbols), allowing fine-grained per-declaration C vs C++ interoperability without requiring header files. Stripped procedure names without leading underscores are emitted by default for 64-bit ABI compatibility unless overridden by `ALIAS`.

## Runtime Architecture

`lib/src/` builds into `lib/libqbx64.a`. Self-contained runtime without third-party libraries.

- Organized under `lib/src/<subsystem>/` (`audio`, `network`, `window`, `graphics`, `console`, `system`, `filesystem`, `codec`) + top-level `lib/src/*.cpp`.
- Shared state lives in `qbx_<subsystem>.hpp` (public) and `qbx_<subsystem>_internal.hpp` (internal).
- **No assembly language** in runtime, compiler, or IDE.
- **Dependency hierarchy** (use earliest applicable):
  1. C++20 standard library (`<algorithm>`, `<filesystem>`, `<chrono>`, `<thread>`, `<mutex>`, `<charconv>`).
  2. C standard library (`<cstdio>`, `<cstdlib>`, `<cstring>`, `<cmath>`, `<ctime>`).
  3. Common POSIX APIs available via LLVM-MinGW Clang (`stat`, `localtime_r`, `setenv`, `dlfcn.h`).
  4. Clang compiler intrinsics (`__builtin_clz`, `__builtin_ctz`, `__builtin_popcount`, `__builtin_bswap`).
  5. OS-specific APIs as last resort (Win32, termios, X11, Cocoa). Must support Linux, macOS, and Windows.
- **Threading model:** Generated BASIC program (`qbx_main`) runs on a child thread. Main process thread owns window/OpenGL context and runs `MainLoop` command queue. Dispatched via `QBX::MainLoop::RunOnMainThread()`.

Core subsystems:

| Subsystem | Files | Responsibility |
| --------- | ----- | ---------------- |
| Core | `qbx.*`, `qbx_mainloop.*` | Globals, `_MEM`, `DataStore` (`DATA`/`READ`/`RESTORE`), main-thread dispatcher. |
| Input | `qbx_input_state.*` | `QBX::InputState` and `QBX::Input` (`MouseX`, `KeyHit`, `Inkey`, `_DEVICES`, `_AXIS`, `_BUTTON`). |
| Graphics | `qbx_graphics.*`, `graphics/*.cpp` | OpenGL + software rasterizer: `SCREEN`, `CLS`, `PSET`, `LINE`, `CIRCLE`, `PAINT`, `POINT`, `_DISPLAY`. |
| Math | `qbx_math.hpp` | `QBX::Math` builtins (`Sin`, `Cos`, `Sqrt`, `Abs`, `Sgn`, `Int`, `Fix`, etc.). |
| String | `qbx_string.*`, `qbx_str.cpp`, `qbx_format.hpp` | `QBX::DString`, `String` helpers (`Space`, `Chr`, `Asc`, `Compare`), `PrintUsing`. |
| System | `qbx_system.*`, `qbx_clock.hpp`, `qbx_error.hpp` | Process lifecycle, clock (`Date`, `Time`, `Timer`), errors (`QBX::Error`). |
| Window | `qbx_window.*`, `lib/src/window/` | Native window creation and events (Win32, X11, Cocoa). |
| Console | `qbx_console.*`, `qbx_console_terminal*.cpp` | Console I/O: `CLS`, `LOCATE`, `COLOR`, `WIDTH`, `INPUT`, `INKEY$`. POSIX ANSI terminal + Win32 console. |
| Storage | `qbx_fileio.*`, `qbx_filesystem.*` | File handles (`OPEN`, `PRINT #`, `INPUT #`, `EOF`) and directory ops (`KILL`, `CHDIR`, `FREEFILE`, `_FILEEXISTS`). |
| Network | `qbx_network.*` | TCP/IP sockets (`_OPENCLIENT`, `_OPENHOST`) and HTTP/HTTPS (WinHTTP on Windows, libcurl POSIX). |
| Codec | `qbx_codec.*` | Base64, deflate/inflate, CRC-32, MD5, SHA-1, SHA-256. |
| GUI | `qbx_gui.cpp`, `qbx_gui_mac.mm` | Native dialogs (`BEEP`, `_MESSAGEBOX`, `_OPENFILEDIALOG$`, `_SAVEFILEDIALOG$`, `_NOTIFYPOPUP`). |
| Audio | `qbx_audio.*`, `lib/src/audio/` | Native audio (`winmm`, ALSA, `AudioQueue`) + decoders for WAV, MP3, Ogg Vorbis, FLAC. |

### Display, Output & Process Lifecycle

- **Default GUI Window & `SCREEN 0`**: Programs launch in GUI mode with default `SCREEN 0` (80x25) unless `$CONSOLE:ONLY` is set. `PRINT` routes to the graphics canvas by default, and to stdout under `$CONSOLE:ONLY` or `_DEST _CONSOLE`.
- **`_ECHO` Language Extension**: Outputs directly to `stdout` in all modes. Test suites must use `_ECHO` for deterministic output verification.
- **`END` vs `SYSTEM` Semantics**:
  - `SYSTEM [code]`: Immediately exits process without prompting.
  - `END [code]`: Displays `"Press any key to continue"` (GUI/Win console) / `"Press enter to continue"` (POSIX console) and waits for user input.
  - Falling off the bottom of the main module executes `END`. Test cases must terminate with `SYSTEM` to prevent hanging CI pipelines.

### Viewports & Coordinates

- `CIRCLE`, `PAINT`, `POINT`, and `GET`/`PUT` map logical coordinates through `PMap` and apply `VIEW` origin offsets, clipping pixels and scanlines to the active viewport.

### Platform Portability & Runtime Quirks

- **macOS environment**: `<crt_externs.h>` with `_NSGetEnviron()` is used instead of POSIX `extern "C" char **__environ;`.
- **macOS Cocoa/OpenGL Window Handles**: The macOS window backend `State` struct tracks `NSOpenGLContext *context` (mapped to `Window::GetHandle(2)`), and CoreGraphics bitmap context creation casts `CGImageAlphaInfo` and `CGBitmapInfo` to `uint32_t` to avoid C++20 `-Wdeprecated-anon-enum-enum-conversion`.
- **macOS GLU Callbacks & Deprecation**: Apple's `<OpenGL/glu.h>` does not declare `_GLUfuncptr` (declaring `GLvoid (*CallBackFunc)()` instead); POSIX callback targets use standard `void (*)()`. GLU deprecated API warnings are silenced on Clang.
- **Windows Headers & NOMINMAX**: `<windows.h>` and Windows SDK `<minwindef.h>` define `min` and `max` macros unless `NOMINMAX` is defined. Always define `NOMINMAX` before including `<windows.h>` and pass `-DNOMINMAX` via `CXXFLAGS` in `Makefile` to prevent macro collision with `std::min` and `std::max`.
- **Windows MSVC UCRT & Winsock**: MSVC UCRT does not declare POSIX `ssize_t` (Winsock `recv` returns `int`), and `-D_CRT_SECURE_NO_WARNINGS` is passed on Windows to avoid security deprecation warnings on CRT routines.
- **MinGW precision**: `__mingw_snprintf` is used in `qbx_str.cpp` to prevent 80-bit x87 `long double` truncation for `_FLOAT`.
- **Display Canvas**: `GraphicsContext::Display` passes positive `tex.height` to the software layer (negative is reserved for OpenGL hardware FBOs to prevent vertically mirrored rendering).
- **Legacy MS-DOS Deprecation**: Obsolete 16-bit real-mode hardware/driver constructs (`ABSOLUTE`, `INTERRUPT`, `INTERRUPTX`, `DEF SEG`, `VARSEG`, `INP`, `OUT`, `WAIT`, `IOCTL`, `IOCTL$`) evaluate arguments for side-effects and raise Runtime Error 80 (`Feature removed`) (or Error 52 for closed files in `IOCTL`/`IOCTL$`). `PEEK` and `POKE` on addresses `< 0x10000` raise Error 80. See `doc/extensions/legacy-dos.md`.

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

The IDE is an interactive, graphics-only editor (`qbx64 [options] [source1.bas] ...`). Help (`-h`) and version (`-v`) display native GUI dialogs (`_MESSAGEBOX`). Batch compilation and formatting are handled by `qbc`.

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

### Test commands

Tests are orchestrated by a native C++20 test runner (`test_runner` / `test_runner.exe`) built with Catch2 v3.16.0 (amalgamated in `tests/catch2/`), removing all scripting/shell dependencies.

```bash
make test                               # Run full compile test suite
make test ARGS="[arrays]"               # Run a single category
make test ARGS="[strings],[math]"       # Run multiple categories
./test_runner [arrays]                  # Run directly via CLI
./test_runner [qbasic]                  # Run legacy QBasic smoke test suite
./test_runner --compiler ./my_qbc       # Custom compiler path
./test_runner --list-tests              # List all test cases
```

Test files live in `tests/compile_tests/<category>/`. Error tests use `.err`; flag overrides use `.flags`; multi-TU modules use `.modules`.

## Coding Conventions

### General

- **Subprocess spawning is restricted to `QBX::Process` (runtime) and `QBC::Process` (compiler).** Do not call `system()`, `popen()`, `fork()`/`exec*()`/`CreateProcessA`/`ShellExecuteExA` directly, and do not use `uname`.
- **No `ON ERROR` in compiler/IDE code.** Internal code uses structured checks (`_FILEEXISTS`, `_DIREXISTS`).
- **C++ standard floor:** `gnu++20`.
- **No `using namespace std;`.** Always fully qualify (`std::string`, `QBX::String`).
- **Fixed-width types:** Use `<cstdint>` types (`int32_t`, `uint8_t`, `int64_t`). Avoid `int`, `long`, `short`.
- **No magic numbers:** Use named constants and typed `enum class` enumerators (e.g. `Error::Raise(Error::Code::IllegalFunctionCall)`).
- **No raw keyword string literals for dispatch:** Use `TokenKind` and the `Builtins` registry.
- **Logging:** Use `QBX::Log` (or `std::fprintf`/`std::cerr` for simple diagnostics).
- **Memory management:** Prefer standard containers, RAII, and smart pointers (`std::unique_ptr`, `std::shared_ptr`) over raw allocations.
- **OS detection:**
  - C++: `__APPLE__` → `__linux__` → `_WIN32`.
  - BASIC: `MACOSX`/`MAC`/`MACOS`, `LINUX`/`LNX`, or `WIN`/`WINDOWS` set for host OS.

### C++ & Generated Code Naming

- **C++:** Types `CamelCase`, functions `CamelCase`, variables `camelBack`, `constexpr` `CamelCase`, global constants `g_camelBack`.
- **Emitted C++ identifiers:**
  - Functions: `FUNC_Name`, Subroutines: `SUB_Name`, Types: `TYPE_Name`
  - TYPE fields: `mbr_FieldName` (prevents C++ keyword/header conflicts)
  - ENUM members: `val_MemberName`
  - Labels: `LABEL_Name`
  - Variables: `VAR_<CPPTYPE>_name` (e.g. `VAR_INT32_i`, `VAR_STRING_s`)
- **Tooling:** Follow `.clang-tidy` and `.clang-format`. Run `make format-cpp` after C++ edits and `make format-basic` after BASIC edits.

### BASIC Conventions

- One namespace per `.bi` file. Exported members use `Namespace_VerbNoun` or `Namespace_TypeName`.
- Use fully-qualified `Module_Name` for cross-module calls.
- Use `SELECT CASE AS CONST` on integer constants for dispatch in IDE modules.
- Use `CONST` for module constants and `DIM SHARED` for mutable state.
- Update `doc/extensions/metacommands.md` when adding metacommands.

## Working with Compiler & Runtime

- **Add builtin:** Add token (`token.hpp`), keyword (`keywords.hpp`), builtin ID/mapping (`builtins.hpp`), semantic check (`semantic_analyzer.hpp`), codegen (`code_generator.hpp`), runtime helper (`lib/src/qbx_*.cpp`), compile test (`tests/compile_tests/`).
- **Add statement:** AST node (`ast.hpp`), parse (`parser.hpp`), analysis (`semantic_analyzer.hpp`), codegen (`code_generator.hpp`), runtime support, tests.
- **Constant folding:** `SemanticAnalyzer::EvalConstExpr` folds compile-time operations. Keep in sync with runtime semantics.
- **Numeric limits:** Prefer `std::numeric_limits` and `QBX::Math`. Out-of-range values raise `Error::Overflow`.
- **Strings:** `QBX::DString` returns by value with copy elision. Helpers live in `qbx_string.*` and `qbx_str.cpp`.
- **Graphics dispatch:** Window/OpenGL calls must run on main thread via `QBX::MainLoop::RunOnMainThread()`.
- **Error handling:** `QBX::Error::Raise(Error::Code, line, file)`. Emitted C++ statements wrap with `QBC_ERROR_CHECK`.

## Error Message Style

1. **Mention offending item:** `'x'`, `'foo'`.
2. **Start with capital letter;** sentence fragment; no trailing period.
3. **Quote code names:** `'MySub'`, `'INTEGER'`.
4. **Avoid exclamation marks:** `Cannot change number of elements in array 'foo'`.
5. **Specific type mismatches:** `Type mismatch in DIM initializer for 'c': expected _BYTE, got SINGLE`.
6. **BYREF / missing argument:** `BYREF parameter 'x' requires an assignable argument`, `Missing argument 'n' for call to 'AddOne'`. Update matching `.err` tests when modifying diagnostics.

## Project State & Key Learnings

### Current Status

- **Pipeline:** Header-only C++20 compiler (`src/compiler/*.hpp`) and self-contained runtime (`lib/libqbx64.a`).
- **Target Parity:** Full QB64-PE v4.7.0 compatibility achieved (precision promotions on input builtins, `_UPTIME#`, `_DESKTOPREFRESHRATE&`, `_MOUSEDISABLED%%`, `_MOUSEHIDE _DISABLE`, `_WINDOWHANDLE`, `_WINDOWSIZELIMIT`, `_MOUSECURSOR`, cross-platform lock key functions). All legacy `TODO.txt` backlog items completed.
- **File I/O Modernization:** `FILEATTR([#]fileNumber, attribute)` implemented (attribute 1 = mode 1/2/4/8/32, attribute 2 = `fileno()`, returning `_INTEGER64`). `qbx_fileio.cpp` standardized on C standard library `FILE*` with full 64-bit positioning/sizing (`_fseeki64`/`fseeko`, `_ftelli64`/`ftello`, `_filelengthi64`/`fstat`).
- **Program Control & Execution (`RUN` & `CHAIN`):** `RUN [line_number | filespec$][, command_parameters$]` and `CHAIN moduleName$[, command_parameters$]` implemented. In-process restart unwinds procedure frames via `RunRestartException`, resets all variables, closes files (`CloseAll()`), restores `DATA` (`DataStore::Restore(0)`), resets error state (`Error::Reset()`), and resets PRNG (`Random::Reset()`). Out-of-process handoff resolves executables across exact path, `.exe`, `_STARTDIR$`, and `PATH`, launches child asynchronously via `Process::Run(..., wait=false)`, and exits parent immediately via `EndException(0)`.
- **Procedure Invocation (`CALLS`):** QuickBASIC 4.5 / PDS 7.1 `CALLS` statement implemented with full syntax and semantic parity to `CALL` (both requiring parentheses when arguments are provided), with flat 64-bit reference passing.
- **Language Linkage (`CDECL`):** Microsoft QuickBASIC 4.5 / PDS 7.1 `CDECL` keyword implemented with per-declaration **Strict Dichotomy** linkage: `CDECL` explicitly designates C language linkage (`extern "C"`, unmangled symbols), while non-`CDECL` external declarations produce C++ linkage (mangled symbols), supporting mixed C and C++ interfacing across standalone declarations and `DECLARE LIBRARY` blocks without requiring C/C++ header files.
- **Native GLU Library Integration & Complete GLU 1.2 Suite**: Integrated native system GLU library without third-party dependencies across Windows (`glu32.dll`, `-lglu32`), Linux (`libGLU.so.1`, `-lGLU`), and macOS (`OpenGL.framework`). Replaced internal math-based `_gluPerspective` with native `::gluPerspective`, and added complete first-class support for all 51 standard SGI GLU 1.2 functions across Matrix/View transformations (`_gluPerspective`, `_gluLookAt`, `_gluOrtho2D`, `_gluPickMatrix`, `_gluProject`, `_gluUnProject`), Mipmapping/Scaling (`_gluScaleImage`, `_gluBuild1DMipmaps`, `_gluBuild2DMipmaps`), Error/Strings (`_gluErrorString$`, `_gluGetString$`), Quadrics (11 functions), Tessellation (14 functions), and NURBS curves/surfaces (15 functions).
- **Strict Procedure Dichotomy for OpenGL & GLU Builtins**: All OpenGL and GLU procedures returning non-void values are implemented strictly as **`FUNCTION`s only** (e.g. `_gluProject`, `_gluUnProject`, `_gluScaleImage`, `_gluBuild1DMipmaps`, `_gluBuild2DMipmaps`, `_gluNewQuadric`, `_gluNewTess`, `_gluNewNurbsRenderer`, `_gluErrorString$`, `_gluGetString$`, `_glGetError`, `_glGenLists`, `_glGetString$`, `_glIsEnabled`, `_glIsList`, `_glIsTexture`, `_glAreTexturesResident`, `_glRenderMode`). Bare statement invocation without using the return value is rejected at compile time with `FUNCTION '<name>' cannot be called as a statement without using its return value; use CALL to discard it`. Invocations via `CALL[S] <name>(...)` or `CALL[S] <name>` safely discard return values via `static_cast<void>(...)`. Plain `void` procedures are implemented as statements (`SUB`), callable either bare or via `CALL`.
- **Pointer & Handle Typing as `_UNSIGNED _OFFSET`**: All pointer parameters and handle return values across OpenGL and GLU (quadrics, tessellators, NURBS renderers, matrix buffers, viewports, coordinates, pixel buffers, and callback functions) are typed as `_UNSIGNED _OFFSET` (`BuiltinType::UnsignedOff()`, `uintptr_t`) instead of `LONG` or signed `_OFFSET`.
- **File Concurrency (`LOCK` & `UNLOCK`):** QuickBASIC 4.5 / PDS 7.1 `LOCK` and `UNLOCK` statements implemented with full cross-platform parity across Windows (Win32 kernel `LockFile` / `UnlockFile`), Linux, and macOS (POSIX `fcntl(fd, F_SETLK, &flock)` advisory record locking). Supports all four syntax variations (whole file, single record/byte, range from start, and explicit range), record offset calculations for `RANDOM` and `BINARY` files, whole-file enforcement for sequential files, strict exact-matching pair tracking in `FileState`, immediate non-blocking failure raising Error 70 (`Permission denied`) on collision or mismatch, and automated cleanup on file close.
- **Runtime Library Delegation & Codegen Simplification (`PALETTE USING`, Packing/String, Memory, Delays, Array Bounds)**: Eliminated inlined runtime-like loops and immediately-invoked lambdas (`([&]() { ... }())`) across code generation:
  - `PALETTE USING`: delegated to `QBX::Graphics::PaletteUsing` in runtime (`lib/src/qbx_graphics_context.*` and `lib/src/qbx_graphics.*`), handling 16-color (`INTEGER` / `LONG`) vs 256-color (`_UNSIGNED LONG`) mode palette mapping, `-1` skip values, and contiguous memory reading.
  - String & Packing Builtins: `MKI$`, `MKL$`, `MKS$`, `MKD$`, `MKSMBF$`, `MKDMBF$`, `CVI`, `CVL`, `CVS`, `CVD`, `CVSMBF`, `CVDMBF`, `STRING$`, `_MK$`, and `_CV` replaced by runtime functions/templates in `QBX::String::*` (`lib/src/qbx_string.hpp` & `lib/src/qbx_str.cpp`).
  - Memory Operations: `_MEMFILL`, `_MEMPUT`, `_MEMGET`, and `_MEM(...)` block creation across scalar variables, dynamic arrays, and fixed arrays delegated to runtime functions/templates in `QBX::Memory::*` (`lib/src/qbx_memory.hpp` & `lib/src/qbx_memory.cpp`).
  - Delays & Timer Loops: `_DELAY` and `SLEEP` loops/event dispatch delegated to `QBX::Timer::Delay` and `QBX::Timer::Sleep` (`lib/src/qbx_timer.hpp`).
  - Dynamic Array Bound Evaluation: `DIM a(lb TO ub)` runtime dimension size calculation centralized into `QBX::ArrayDimensionSize(lb, ub)` in `lib/src/qbx_array.hpp`.
- **Signal Handling & IPC (`ON SIGNAL` & `SIGNAL`)**: Microsoft PDS 7.1 / VBDOS `ON SIGNAL(sig%) GOSUB {label | 0}` and `SIGNAL[(sig%)] {ON | OFF | STOP}` implemented with cross-platform async-signal-safe event dispatch across Windows (`SetConsoleCtrlHandler` console event traps) and POSIX / Linux / macOS (`sigaction` with `SA_RESTART`). Signals map standard OS interrupts: 1 = SIGINT/Ctrl+C, 2 = SIGPIPE, 3 = SIGTERM/Close, 4 = SIGBREAK/Ctrl+Break/SIGQUIT, 5 = SIGUSR1/Flag A, 6 = SIGUSR2/Flag B, 7 = SIGHUP/Logoff. Supports `STOP` queueing, `OFF` event dropping, automatic `STOP` in-handler anti-recursion guard with automatic `ON` restoration on `RETURN`, AST thunk generation (`__qbc_signal_handler_<label>()`), and `SIGNAL sig% [, pid&]` (or `CALL SIGNAL(...)`) for raising signals and inter-process event signaling (`kill()` on POSIX, `GenerateConsoleCtrlEvent` on Windows). Adheres strictly to BASIC procedure invocation rules: bare `SIGNAL` statements forbid enclosing argument lists in parentheses, while `CALL[S] SIGNAL(...)` strictly requires them.
- **User Event Trapping & Multi-Channel Notification (`ON UEVENT`, `UEVENT`, & `SETUEVENT`)**: Microsoft QuickBASIC 4.5 / PDS 7.1 / VBDOS 1.0 `ON UEVENT[(channel%)] GOSUB {label | 0}`, `UEVENT[(channel%)] {ON | OFF | STOP}`, and `SETUEVENT [channel%]` implemented with complete backward compatibility for legacy single-channel user events (omitted channel defaults to 1 for `ON UEVENT` and `SETUEVENT`, and applies globally to all channels for `UEVENT ON|OFF|STOP`) and extended to support **unlimited dynamic user event channels** (`channel >= 1`). Runtime state is managed by `QBX::UEvent` with a sparse channel map (`std::unordered_map<int64_t, UEventSlot>`), strict chronological FIFO event dispatch across all channels via an internal FIFO event queue and deferred queue, atomic non-blocking check (`g_pendingCount`) in `QBC_ERROR_CHECK`, anti-reentrancy suppression during handler execution, automatic drain on `RETURN`, immediate wakeup of delay/sleep loops (`_DELAY`, `SLEEP`), AST thunk generation (`__qbc_uevent_handler_<label>()`), procedure invocation via `CALL[S] SETUEVENT[(channel%)]` with strict prohibition of parentheses on bare `SETUEVENT`, and a public C/C++ native triggering API (`extern "C" void SetUEvent(int64_t channel = 1);` / `QBX_SetUEvent`).
- **Active Blockers:** None currently.
- **CI Status:** 100% test pass across Linux, macOS, and Windows on both x86-64 and ARM64.
- **Catch2 Native Test Harness & Complete PowerShell Removal**: Replaced legacy PowerShell test scripts (`run_tests.ps1`, `compile_tests.ps1`, `qbasic_tests.ps1`, `assert.ps1`, `colors.ps1`, `build.mk`) with a high-performance native C++20 Catch2 v3.16.0 test harness (`test_runner` / `test_runner.exe`). Features custom Catch2 command-line options (`--compiler`/`--qbc`, `--timeout`), cross-platform process runner with line ending normalization and timeout guards, dynamic runtime discovery of compile test categories and QBasic suites, automatic execution of `.bas` programs, comparison of stdout to `.output`, and error diagnostics against `.err`. All PowerShell prerequisites removed from `README.md`, `Makefile`, and CI/Release workflows.
- **Authentic VGA 8x14 Font & Agent Skills**: Hooked up the authentic VGA BIOS 8x14 bitmap font (`lib/src/fonts/vga8x14.hh`) directly into `GraphicsContext::LoadBuiltinFonts()` (replacing downsampled 8x16 derivation). Imported and modernized workspace agent skills under `.agents/skills/` (`feature-implementation`, `test-compiler`, `memory-leak-investigation`). Retired the obsolete `qbc-old` prototype codebase.
- **CI/CD Architecture & Local Composite Action**: GitHub Actions workflows maintain strict separation of concerns between testing (`.github/workflows/ci.yml`) and distribution publishing (`.github/workflows/release.yml`). Shared dependency setup logic across Linux (`apt-get` packages), Windows (direct download and extraction of the latest `mstorsjo/llvm-mingw` release zip for both x86_64 and ARM64 to `C:\llvm-mingw`, registered in `$env:GITHUB_PATH`), and parallel build configuration (`MAKEFLAGS=-j<cores>`) is centralized into the local composite action `.github/actions/setup-toolchain/action.yml`. Both workflows share the exact same 6-platform matrix (`linux-x64`, `windows-x64`, `macos-x64`, `linux-arm64`, `windows-arm64`, `macos-arm64`). In-progress CI runs cancel on new branch pushes (`cancel-in-progress: true`), and release builds run the full test suite before packaging.

### Key Architectural Learnings & Pitfalls

- **Strict Procedure Dichotomy on Graphics & Utility Builtins (GL/GLU)**: Treating all graphics commands uniformly as void statements causes silent data loss on functions that produce return values (such as `glGetError`, `glGenLists`, `gluProject`, `gluNewQuadric`), while allowing functions to be called without `CALL` violates QuickBASIC syntax rules. Enforcing the strict dichotomy via `QBC_GL_BUILTIN` (void statements, added to `statementBuiltins_`) and `QBC_GL_FUNCTION` (typed functions, excluded from `statementBuiltins_`) guarantees that return values cannot be inadvertently ignored at compile time, permits calling in expressions without parentheses for 0-argument builtins via `GenVariable`, and allows explicit return-value discarding via `CALL` through `GenCallStmt`.
- **Chronological FIFO Event Preservation Across Channels (`ON UEVENT`)**: In a multi-channel user-event architecture, channels suspended via `STOP` or suppressed during active handler execution must not be drained in unordered hash-bucket order when re-enabled. While per-channel state is tracked in a sparse map (`std::unordered_map<int64_t, UEventSlot>`), all deferred events triggered during `STOP` or active handler execution are preserved in a chronological `std::deque<int64_t> deferredQueue`. When a channel or all channels transition to `ON`, or when an active handler executes `RETURN`, matching events are transferred from `deferredQueue` to `readyQueue` in the exact chronological order in which they were triggered, maintaining strict FIFO event delivery across all user event channels.
- **Async-Signal Safety & In-Handler Re-entrancy (`ON SIGNAL`)**: POSIX raw signal handlers run on arbitrary operating system signal threads where invoking non-async-signal-safe functions or mutating complex runtime state causes deadlocks or memory corruption. The runtime subsystem `QBX::Signal` isolates OS signal traps to atomic pending flag updates and wakes the main event loop (`cv.notify_all()`, `EventTick = 2000`). Trapped signals are dispatched synchronously on the BASIC program thread at statement checkpoints in `QBC_ERROR_CHECK`. Following PDS 7.1 specifications, when a handler begins executing, its signal slot automatically transitions to `STOP` (preventing recursive re-entrancy, with subsequent signals accumulating in `pendingCount`), and upon executing `RETURN`, `QBX::Signal::EndHandler` restores the slot to `ON` (unless explicitly turned `OFF` inside the handler). `QBC_ERROR_CHECK` drains queued signals via a loop before returning to main execution.

- **Ambiguous `{}` Assignment on Multi-Overload Types (`FString`)**: When resetting variables via `= {}`, types with multiple `operator=` overloads accepting default-constructible arguments (such as `QBX::FString<N>`, which defines `operator=(std::string_view)` and `operator=(const DString &)`) cause C++ compiler ambiguity errors because `{}` can construct either candidate. In `CodeGenerator::EmitClearVariables`, fixed-string variables must be explicitly typed (`varName = QBX::FString<N>{};`).
- **File Locking Kernel Differences (Windows vs POSIX)**: Windows `LockFile` takes 64-bit offsets and byte counts (`DWORD` low and high parts), where `0xFFFFFFFFFFFFFFFFULL` locks from offset 0 to infinity. POSIX `fcntl` with `F_SETLK` takes `struct flock` where `l_len = 0` is the standardized idiom for locking from `l_start` to EOF. While Windows kernel locks are handle-scoped and mandatory, POSIX locks are process-scoped and advisory. Maintaining an in-memory `activeLocks` list in `FileState` ensures strict exact-matching pair validation (Error 70 on mismatch) across both Windows and POSIX.
- **C vs C++ Linkage Under Strict Dichotomy**: Emitting `extern "C"` on external declarations prohibits C++ function overloading and requires exact matching signatures. In bare `DECLARE LIBRARY` blocks without library names, CRT/standard library declarations (such as `memset`, `isdigit`) omit redundant prototype emissions when non-`CDECL` and unaliased, allowing them to resolve directly to standard library headers without type conflict errors.
- **Compiler Root & Support Include Resolution Across Working Directories**: When `qbc` is invoked with a relative or absolute path from a working directory outside the repository (e.g. `..\qbx64\qbc .\prog.bas`), `Preprocessor::ResolveWorkspaceRelativePath` previously only walked up from `fromFile` and `current_path()`. Standard compiler support files (`inc/color0.bi`, `inc/color32.bi`, `inc/qb.bi`, etc.) failed to resolve with `support include file not found for $COLOR:...`. `Preprocessor` now maintains `compilerRoot_` (auto-detected via `AutoDetectCompilerRoot` using OS binary path discovery: `GetModuleFileNameA` on Windows, `_NSGetExecutablePath` on macOS, `/proc/self/exe` on Linux, walking up to locate `inc/` alongside `lib/src/qbx.hpp` or `lib/libqbx64.a`, and overridden via `opts.compilerExePath`), ensuring compiler-bundled includes resolve seamlessly from any working directory while preserving priority for project-local and cwd files. Win32 `GetModuleFileNameA` is forward-declared using `struct HINSTANCE__*` to avoid `<windows.h>` macro pollution (such as `LoadImage` renaming `BuiltinId::LoadImage`).
- **C++ Try-Block Jump Restriction on In-Process `RUN`**: In C++, jumping via `goto` directly from a `catch` block to a label inside the enclosing `try` block is prohibited (`cannot jump from this goto statement to its label (jump bypasses initialization of try block)`). In-process `RUN` resolves this by setting `__qbc_resume_stmt = (targetLabelId == 0 ? 0 : -targetLabelId)` in the `catch (const RunRestartException &)` block and executing `continue;` to re-enter `while (true) { try { ... } }`, where resume dispatch executes inside the `try` block and jumps safely to the target label.
- **Varargs Stack Hygiene**: Newlines in multi-argument statements (`LINE`, `CIRCLE`) must not push dummy tokens onto the evaluation stack, which corrupts varargs argument counts.
- **QBasic 1.1 Binary Format (`magic=2300`)**: Local symbols are completely stripped in binary files. The decoder auto-generates `LVAR_<offset>` for local offsets `< 0x60` to avoid reading out-of-bounds junk strings.
- **Procedure-Scoped `SHARED` Statement Semantics**: Following Microsoft QuickBASIC 4.5 / PDS 7.1 and QB64-PE specifications, `SHARED` without `DIM` is restricted to procedure scopes (`SUB`, `FUNCTION`, `DEF FN`) and prohibited at module level (raising compile error `SHARED not allowed outside of SUB/FUNCTION`). Both per-variable (`SHARED var AS type, arr() AS type`) and statement-level typed syntax (`SHARED AS type var, arr()`) with optional `_DYNAMIC`/`_STATIC` array qualifiers are supported. In semantic analysis, shared variables not previously declared at module level are declared at `RootScope()` and aliased into the procedure's child scope. In code generation, `GenStmt` aliases root symbols into the procedure scope so that procedure-scoped `REDIM` on a shared dynamic array resizes the module-level global array without emitting a shadowing local variable declaration, and `CollectLocalVariables` avoids capturing shared variables as local temporaries.
- **BYREF Warning Gating (`-w`)**: Informational warnings regarding default BYREF parameter semantics (such as `literal passed to BYREF parameter... will not affect the caller`, `expression passed...`, `function result passed...`, `type mismatch... temporary copy will be used`, and `using default value for BYREF parameter...`) are gated behind the `-w` CLI flag (`CompilerOptions::showWarnings` / `SemanticAnalyzerOptions::showWarnings`). This prevents walls of text on large idiomatic BASIC codebases while preserving explicit warnings (such as `$WARNING`) and full diagnostic reporting when requested.
- **Dead External Wrapper Pruning in `DECLARE LIBRARY`**: External procedure declarations (`DECLARE LIBRARY`) track usage via `Symbol::isReferenced`. Uncalled external procedures omit wrapper emissions in generated C++, preventing unused declarations or macro wrappers from breaking C++ compilation.
- **Strict Prohibition of Reserved Keywords & Built-in Names (No Exemptions)**: All language keywords and built-in function names (e.g. `CLS`, `VAL`, `FIX`, `TIMER`, `POS`, `PRINT`, etc.) are strictly reserved words and completely prohibited as user identifiers across all declarations without exception. This includes variables, constants, procedures, parameters, `FOR` loop variables, labels, `COMMON`, `SHARED`, UDT type names (`TYPE <name>`), UDT member fields (`field.name`), enum names (`_ENUM <name>`), and enum members (`_ENUM ... member ...`). `ValidateUserIdentifier` unconditionally rejects any identifier collision with compile error `Identifier '<name>' is a reserved keyword`. In `CheckLvalue`, built-in functions (`var->builtinId != BuiltinId::None`) are unconditionally non-assignable.
- **Constant Argument Evaluation & BYREF Temporaries Across Scopes**: When passing constants to procedure parameters passed by reference (`BYREF`), `CodeGenerator` must generate an lvalue temporary copy (e.g. `uint32_t __qbc_byref_tmp_N = ...;`) to prevent C++ compiler errors when binding literal/constant rvalues to mutable lvalue references (`uint32_t&`). Previously, unsuffixed references to suffixed constants (e.g. passing `LemonYellow` when defined as `CONST LemonYellow~& = ...`) caused `IsConstExpression` and `IsAssignableExpr` to fail lookup because `Scope::Lookup` does not probe type suffixes, and `constInlineScopes` was empty inside procedure definitions because module-level `ConstStmt`s were not scanned prior to procedure code generation. `CodeGenerator` now executes `CollectModuleConstants(tu)` prior to procedure emission so all module constants populate `constInlineScopes[0]`, and unified symbol lookup `FindVariableOrConstSymbol` probes `kQbLookupSuffixes` so `IsConstExpression`, `IsAssignableExpr`, and `GenVariable` consistently identify constants and create required BYREF temporaries.
- **Intermediate Build Artifact Cleanup & Failure Hygiene**: `qbc` creates several intermediate files during compilation: `.bas.cpp` C++ sources, `.tmp.o` objects for auxiliary C inputs, and (on Windows with `$EXEICON` or `$VERSIONINFO`) temporary `.bas.rc` resource scripts and `.bas.res.o` compiled COFF resource objects (matching the source-extension-preserving convention of `.bas.cpp`). To ensure zero filesystem littering across both failure and success states: (1) In `CompileGeneratedCpp`, a `ResourceCleanup` RAII guard guarantees that `.bas.res.o` compiled resource objects are removed immediately upon linking completion or failure, and `.bas.rc` scripts are removed unless `-z1`/`opts.keepCpp` is active. (2) On native compilation/linker failure (`rc != 0`), any partially written or broken output binaries (`outputPath`) are removed immediately. (3) In `CompileFile`, if code generation fails, any empty or partial `.cpp` file is removed unless `opts.keepCpp`. (4) In `qbc.cpp`, all `generatedCppPaths` are removed unconditionally unless `-z0` or `-z1` is active, and all `tempObjectFiles` are removed unconditionally on exit, ensuring failed builds, multi-file build aborts, and successful runs never leave orphan temporaries on disk.
- **Unformatted Flush-Left Intermediate C++ Code Generation**: The intermediate `.cpp` files generated by `CodeGenerator` are ephemeral compilation artifacts targeting native compiler ingestion rather than human reading. To optimize compilation speed, minimize I/O overhead, and conserve disk space, all indentation logic (`indentLevel`, `EmitIndent()`, `IndentGuard`) and manual indentation updates have been eliminated. All code is emitted flush-left (0 leading whitespace). Additionally, `EmitLine()` strictly drops empty lines, and array/table emitters (`DATA` arrays, embedded assets) emit compact delimiter formatting (rows separated by `,\n` without leading spaces or trailing newlines). If a developer needs to inspect the intermediate `.cpp` file, standard tools such as `clang-format` or IDE code formatters can format it on demand.
- **CI Test Harness Rules**: Test cases must output via `_ECHO` (never `PRINT`) and terminate with `SYSTEM` (never `END`) to avoid hanging automated CI runners on interactive keypress prompts.
- **Rvalue Binding in Runtime Memory Put Operations**: `_MEMPUT m, offset, val` can be called with temporary or rvalue expressions (e.g. `_MEMPUT m, offset, 99999&`). Passing by non-const reference or taking address-of `&(val)` fails C++ compilation. Defining `template <typename T> inline void Put(intptr_t offset, const T &src)` in `qbx_memory.hpp` allows `src` to bind by `const T &` and naturally extend temporary lifetime while supporting both lvalues and rvalues.
- **PALETTE USING Type Distinction in Legacy BASIC vs 32-bit**: In screen modes 1, 2, 9 (EGA 64k), and 10 (EGA/VGA monochrome), the palette size is 4 or 16 colors and color values are 16-bit `INTEGER` or 32-bit `LONG`. In screen mode 13 and QB64-PE 32-bit graphics modes, palette values are 32-bit `_UNSIGNED LONG`. QuickBASIC 4.5 / PDS 7.1 semantics stipulate that an entry of `-1` skips changing that palette slot. Centralizing this logic into `QBX::Graphics::PaletteUsing` in the runtime ensures consistent handling of array strides, bounds checking, and `-1` skip values without inlining loops into the generated C++ source.
- **Parser Edge Cases**: `ParseData()` must not treat `ELSE` as a statement terminator within data items. Bare `PALETTE` emits `ResetPalette()`, and `PALETTE USING` skips `-1` color elements. `VARPTR$(var)` returns `"\x01VAR:<type>:<hex_address>;"`, unpacked by `DRAW`/`PLAY`.
- **Living Project Memory**: `AGENTS.md` is the sole living project reference. Always record new architectural decisions, runtime quirks, and pitfalls here immediately.
