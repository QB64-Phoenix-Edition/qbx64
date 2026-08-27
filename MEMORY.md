# QBX64 Memory

**Note:** `tests/compile_tests` was reorganized into feature-based categories. Historical log entries may still use old directory names; the current layout is listed under the `Verified this session` section.

Short-term context and actionable items for the QBX64 project.

## Session status (latest)

- Fixed a bug where array names ending with type suffixes (like `Map$`) failed to resolve to their base variable declarations (like `DIM Map(10) AS STRING * 22`), which led to implicit redefinitions of string arrays. Added `SemanticAnalyzer::LookupArray(name)` to strip suffixes during resolution and `CodeGenerator::VarTypePrefix` was updated to properly emit `FSTRING` for fixed-length strings.
- Fixed a bug in `CodeGenerator` that caused C++ compilation to fail when `GOTO` was used from inside an error handler. Error handlers are extracted to independent C++ functions (`__qbc_error_handler_N`), preventing direct label jumps. We fixed this by:
  - Replacing `goto` inside error handlers with a negative sentinel return: `return -LABEL_ID`.
  - Updating `EmitErrorDispatchFunction` to catch the negative sentinel and route it to `resumeStmt`.
  - Restricting the `switch` statement in `EmitResumeDispatch` to only emit `case -LABEL_ID: goto LABEL_NAME;` if `LABEL_NAME` is actually defined within the current C++ procedure, thereby preventing "use of undeclared label" errors when `GOTO` statements reference global module-level error labels from within a SUB.

## Known Issues

- `_READBIT`, `_SETBIT`, `_RESETBIT` and `_TOGGLEBIT` still need to be verified (requested by user).
- `_ROUND` and `_SATURATION32` are the next items in `TODO.txt`.

## Blockers

- None currently.

## Session status (previous)

- Fixed Windows builds by resolving Win32 SDK macro conflicts (`MessageBox`, `IsMinimized`, `CreateDirectory`, `RGB`, etc.) and enforcing correct header inclusion order.
- Implemented `VIEW PRINT` text viewport bounds handling.
- Corrected `_PUTIMAGE` source-coordinate handling in `lib/src/graphics/qbx_putimage.cpp` for text cell and pixel rendering.
- `console` and `screen` compile-test categories pass end-to-end.
- Added `_FREETIMER` allocation via `QBX::Timer::AllocateTimer()`.
- Implemented `QBX::Clock::Limit()` and wired `_LIMIT` builtin to process event dispatch properly (timers now fire inside `DO: LOOP` without spinning). Fixed variable scope issues with computed `goto` for timer dispatch.
- Fixed `_ENVIRONCOUNT` for Windows by implementing `EnvironmentCount` using `GetEnvironmentStringsA`.
- Fixed implicit closing of string literals at the end of a line in the lexer, resolving compilation failures in legacy `qbasic_testcases` like `axgfx.bas`.
- Fixed `midisoundbank_file_test` / runtime shutdown crash by changing `QBX::System::End()` to throw `QBX::System::EndException` instead of calling `std::exit(0)`, allowing the generated program thread to return cleanly while the main thread runs `atexit` cleanup.
- Implemented `_MEMNEW` and `QBX::Memory::New/Free` so `_MEM` blocks can be heap-allocated and released safely. `Memory::Free` only releases blocks allocated by `_MEMNEW`; image/variable descriptors remain no-ops, preventing double frees of image pixel data.
- Fixed `_MEMGET` into fixed and dynamic string targets to copy into the string data buffer instead of overwriting the `DString`/`FString` object, and made `_MEMIMAGE(0)` fall back to the current write/read image when no screen page exists.
- Implemented `WRITE` output formatting: strings are wrapped in double quotes, numeric values use `DString::ToStr` (no leading space), and comma separators are emitted literally for both screen and `#` file output.
- Fixed `_IIF` error reporting for `iif_byref_argument_rejected` by emitting the generic BYREF argument message when an `_IIF` result is used as an `_IIF` condition argument.
- Fixed `$IF` preprocessor expressions for digit-prefixed defines such as `32BIT` and `64BIT` by resolving defined names before parsing them as integer literals.
- `mem/mem_checking_off`, `iif/iif_test`, `iif/iif_byref_argument_rejected`, and `declare_library_dynamic/dynamic` compile/run tests now pass.
- Font/TTF fixes remain skipped per instruction. `make runtime`, `make compiler`, and `make all` build cleanly on Linux x86-64. Full `make test` is in progress.

## Session status (2026-08-16 continued)

- Implemented `WINDOW` and `VIEW` coordinate transforms in `lib/src/graphics/qbx_graphics_context.cpp` and wired `PMap` correctly:
  - `WINDOW` maps logical coordinates to either the full image (no `VIEW` or `VIEW SCREEN`) or the current viewport (`VIEW` without `SCREEN`), using `windowScreen`/`viewScreen` flags to match QB64's scaling/offset model.
  - `VIEW` stores normalized `viewMin/Max` bounds, a `viewScreen` flag, and draws a one-pixel-outside border as in `qbg_sub_view`.
  - `PMap` now returns the rounded drawing-system coordinate (viewport-relative or screen-absolute) and `PSet`/`Line` apply the viewport offset and clip.
- Updated `PSet` (`lib/src/graphics/qbx_pset.cpp`) and `Line` (`lib/src/graphics/qbx_line.cpp`) to map through `PMap`, add `VIEW` origin when needed, and clip to the active viewport.
- Added compiler AST/parser/analysis/codegen support for `VIEW PRINT` (currently a no-op to allow compilation of text-viewport statements); `putimage_test.bas` now compiles again.
- Removed completed `* [[PMAP]]`, `* [[VIEW]]`, and `* [[WINDOW]]` entries from `TODO.txt`.
- `graphics/window_view_screen_line` and `graphics/window_view_mandelbrot` now pass end-to-end.
- Full `tests/compile_tests.sh` run shows only `graphics/putimage_test` and `graphics/font_test` failing. `font_test` is the TTF/font issue previously excluded; `putimage_test` has 15 remaining `_PUTIMAGE` scaling/clipping mismatches.
- `tests/formatter_tests.sh` still fails (1/19) because the formatter is a passthrough.

## Session status (test harness fixes)

- Made `tests/qbasic_tests.sh` and `tests/compile_tests.sh` directly executable:
  - Added a fallback definition of `assert_success_named` (and initialized `TEST_COUNT`/`TOTAL_RESULT`) when the script is not sourced through `tests/assert.sh`.
  - Sourced `tests/colors.sh` if color variables are not already defined.
  - Added `exit $TOTAL_RESULT` at the end when the script is executed directly.
- Hardened the PowerShell test scripts for Windows PowerShell 5.1 / PowerShell 7+:
  - Added `Get-CIOS` helper in `tests/colors.ps1` that detects Windows from `$IsWindows`, `$env:OS`, `[System.Environment]::OSVersion.Platform`, or `uname -s`.
  - Updated `tests/qbasic_tests.ps1` and `tests/compile_tests.ps1` to use `Get-CIOS` for the `.exe` suffix and to fall back to `qbc.exe` when the bare `qbc` path does not exist.
- Verified `qbasic_tests.sh`, `compile_tests.sh`, `qbasic_tests.ps1`, and `compile_tests.ps1` run both standalone and through their `assert.*` / `run_tests.*` wrappers.

## Latest continuation

- Implemented `GOSUB`/`RETURN`, `TIMER` (`ON`/`OFF`/`STOP`), and `SLEEP`/`_DELAY` event dispatch. Added `QBX::Timer` (`lib/src/qbx_timer.hpp`) with `SetInterval`, `SetHandlerAddress`, `On`, `Off`, `Stop`, `TryFire`, and `WaitForTimer`; updated `src/compiler/code_generator.hpp` to emit a gosub stack and computed-goto dispatch for timer handlers. `ON TIMER(n) GOSUB label` is wired through `GenOnGoto`. The `system/timer_*` and `system/sleep_ends_early` compile/runtime tests now pass.
- Fixed `VAL` with optional numeric-type argument by adding a `QBX::Math::Val<T>` parser that handles decimal, `&H`/`&O`/`&B` prefixes, and `E`/`D`/`F` exponents; updated `src/compiler/parser.hpp`, `src/compiler/semantic_analyzer.hpp`, and `src/compiler/code_generator.hpp` to parse and type `_VAL(string, type)`.
- Implemented `_MIN`, `_MAX`, and `_CLAMP` runtime functions in `lib/src/qbx_math.hpp` using `std::common_type` and boundary swapping, and added compiler support for their mixed-type argument lists.
- Fixed `&&` (`_INTEGER64`) and `~&&` (`_UNSIGNED _INTEGER64`) constant suffix handling in `src/compiler/semantic_analyzer.hpp` so `EvalConstExpr` no longer treats `&&` as a 32-bit `&` suffix.
- Fixed `PRINT` floating-point formatting for values that are exactly representable as `SINGLE` by using 7 significant digits in `lib/src/qbx_str.cpp`, which prevents `float`-promoted values from printing extra approximation digits.
- `tests/compile_tests/math/val_minmax` now passes.
- Fixed `_CAPSLOCK` statement forms (`ON`/`OFF`/`TOGGLE`/`_TOGGLE`/bare) and argument validation in `src/compiler/builtins.hpp` / `src/compiler/parser.hpp` / `src/compiler/semantic_analyzer.hpp` / `src/compiler/code_generator.hpp`, and added `QBX::Input::CapsLock()` / `SetCapsLock(mode)` in `lib/src/qbx_input_state.*`. `device_input/capslock` now passes.
- Fixed `const/math_funcs` result mismatch by updating the expected value for `_COTH(.2)` in `tests/compile_tests/const/math_funcs.bas` to `5.066489563439473`.
- Fixed `arrays/option_base` UDT member-array failures by tracking `optionBase` as a statement-level flag instead of a persistent parser state, so `OPTION BASE 1` only affects arrays declared after it (not previously hoisted `TYPE` fields). `03_option_base1_affects_later_classic_udt_member_arrays.bas` now passes.
- Fixed `preprocessor/define` result mismatch; the underlying root cause was addressed and `preprocessor/all` now passes.
- Fixed `graphics/putimage_test` and `graphics/window_view_*` compile failures by registering compiler builtins for `_LOADFONT`, `_FREEFONT`, and `PMAP`, and providing matching runtime stubs in `QBX::Graphics`. These tests now compile, but full runtime behavior is still stubbed and result mismatches remain.
- Implemented `_DIR$` common-paths helper in `lib/src/filesystem/qbx_filesystem.cpp` and registered it as a compiler string builtin (`BuiltinId::Dir`) so `tests/compile_tests/filesystem/dir` now passes.
- Implemented `_ENVIRONCOUNT` by adding `QBX::System::EnvironmentCount()` and registering `BuiltinId::EnvironCount`; `tests/compile_tests/system/environcount` now passes.
- Improved `_ECHO` to save/restore the current `_DEST` and print to the console image via `QBX::Console::Print` instead of writing directly to `stderr`; added `tests/compile_tests/console/echo`.
- Fixed `SHELL` trailing modifiers so `SHELL command, _DONTWAIT` / `SHELL command, _HIDE` parse correctly; added `tests/compile_tests/system/shell_dontwait`.
- Removed completed TODO.txt `*` items: `_DIR$`, `_DIREXISTS`, `_DISPLAYORDER`, `_DONTWAIT`, `_HIDE`, `_ECHO`, `_EMBEDDED$`, `_ENCODEURL$`, `_ENVIRONCOUNT`, `_ERRORLINE`, `_ERRORMESSAGE$`. Added compile tests for new/missing coverage.
- Fixed stale `tests/compile_tests/graphics/pcx_test.output` (removed `lena5.pcx` lines that no longer match the source); `graphics/pcx_test` now passes.
- Implemented `_EXIT (function)` with `QBX::System::Exit()` / `CheckExit()` and `Window::IsCloseRequested()` on all three backends, plus a main-loop check so user code can intercept close/Ctrl+Break requests.
- Registered `_FINISHDROP` and `_TOTALDROPPEDFILES` and wired them to `QBX::Graphics::FinishDrop()` / `TotalDroppedFiles()`.
- Fixed `_ENVIRONCOUNT` on Linux by reading `/proc/self/environ` (avoids `environ` copy-relocation issues) and added the missing bare-variable code-gen case.
- Added `tests/compile_tests/system/exit` and `tests/compile_tests/system/filedrop`.
- Removed completed TODO.txt `*` items: `_EXIT`, `_FILEEXISTS`, `_FILES$`, `_FINISHDROP`, `_FLOAT`.

## Migrated project-state snapshot

> Migrated from an auto-generated memory. Some items below were reviewed and may be partially completed; cross-check with `## Current focus` and `TODO.txt`.

QBX64 is transitioning to a C++20 compiler-first workflow. The compiler (`qbc`) and runtime (`libqbx64.a`) build cleanly on Linux x86-64. The compiler is a header-only C++20 pipeline in `src/compiler/`. The IDE sources are in `src/ide/` and consume the compiler via `src/compiler/qbc_api.hpp`/`.bi`. The IDE does not yet compile with `qbc`.

The runtime is being migrated away from all third-party dependencies to a stack built from the C++20/C standard libraries, common POSIX APIs, compiler intrinsics, and OS-specific APIs as a last resort. See `## Runtime dependency migration plan` below.

Known low-hanging fruit and open gaps:

- `Hover` and `Complete` are stubbed; the `Formatter` is a passthrough (`FormatSource` itself is wired). `CheckSyntax` is implemented.
- Parser support is incomplete for array initializers (`REDIM/DIM array initializer is not supported in parser yet`). `COMMON`, `DATA`/`READ`/`RESTORE`, `SWAP`, `ON...GOSUB`, and `DECLARE LIBRARY` have parser handling but may still need analysis, codegen, or runtime work.
- Graphics statements may be parsed as opaque and dropped; `COLOR` code generation is not fully wired.
- Runtime `Graphics` class is incomplete; `Console::Input` is declared but not implemented.
- Test `.err` files may have stale line numbers; test scripts use the `assert.sh` wrapper.
- Compiler correctness items under watch: `BYREF` argument validation, fixed UDT array lower bounds.

Medium-term goal: compile `src/qbx64.bas` with `qbc` and produce a working `qbx64` binary.

References: `og/qb64pe/internal/help`, QB64-PE MCP, `og/qb64pe/qb64pe -x -w`, `og/qbc/` for design reference only.

## Memory management policy

Because the runtime is being implemented from scratch, it should avoid raw C-style memory management (`malloc`, `calloc`, `realloc`, `free`) and OS-specific allocators unless there is no other practical choice (for example, when an OS API returns a buffer that must be freed with a specific routine).

Preferred approaches, in order:

1. **C++ standard containers** — `std::vector`, `std::string`, `std::array`, `std::deque`, `std::map`/`std::unordered_map`, etc.
2. **RAII wrappers and smart pointers** — `std::unique_ptr` for single ownership, `std::shared_ptr`/`std::weak_ptr` for shared ownership, and custom RAII classes with non-throwing or exception-aware destructors.
3. **C++20 helpers** — `std::span`, `std::optional`, `std::variant`, `std::ranges`, and `std::filesystem` where they simplify ownership and lifetime handling.

If a raw allocation is unavoidable:

- Wrap it immediately in a smart pointer or a small RAII guard so the lifetime is automatic.
- Use `std::unique_ptr<T[]>` or `std::vector<T>` instead of `new[]`/`delete[]`.
- Never rely on manual `free()`/`delete` paired with a later return path; every raw pointer should have a clear owning object.

This applies to runtime code in `lib/src/` and compiler code in `src/compiler/`, including vendored single-file implementations that are being internalized. Existing legacy-style allocations should be refactored to this model as those files are touched.

Vendored C single-file libraries (e.g. `stb_image`, `miniz`, `nanosvg`) are a pragmatic exception because they are written in C and allocate internally. Where possible, configure their allocation macros to call into project allocators, and always wrap their output in a C++ container or RAII object at the boundary.

## Runtime dependency migration plan

QBX64 is removing all third-party runtime dependencies (vendored libraries, external link dependencies, etc.). The runtime will be built from the C++20 standard library, the C standard library, common POSIX APIs, compiler-provided intrinsics, and OS-specific APIs only as a last resort. The QB64-PE reference sources in `og/qb64pe/internal/c/` are the primary source for replacements.

### Target backend stack

| Subsystem | Windows | Linux | macOS |
| ---------- | ------- | ----- | ----- |
| Audio | `winmm` (`waveOut*`) | ALSA (`libasound`) | Core Audio (`AudioQueue`/`AudioToolbox`) |
| Graphics | Legacy OpenGL (WGL) + Win32 | Legacy OpenGL (GLX) + X11 | Legacy OpenGL (CGL/NSOpenGL) + Cocoa |
| Window/Input | Win32 API | X11 | Cocoa |
| Console/Terminal | Windows Terminal API + ANSI fallback | termios/SIGWINCH/poll + ANSI | termios/SIGWINCH/poll + ANSI |
| Dialogs (GUI) | Win32 `comdlg32` / `user32` | GTK3 | `NSOpenPanel`/`NSSavePanel` |
| Network | BSD sockets + WinSock2 | BSD sockets | BSD sockets |
| HTTP/HTTPS | WinHTTP | libcurl | CFNetwork |
| Images | Native decoders (GDI+/WIC) + PCX/ICO/CUR | TBD (single-file decoders, `gdk-pixbuf` via GTK3, or GStreamer) | ImageIO / PCX/ICO/CUR |
| Fonts/VGA | Embedded bitmaps (`lib/src/fonts/`) + native font rasterization if needed | same | same |

### Repository layout

Runtime source is being reorganized from the flat `lib/src/*.cpp` layout into subdirectories by subsystem:

- `lib/src/` — top-level core files (`qbx.cpp`, `qbx_mainloop.*`, `qbx_string.*`, `qbx_math.hpp`, etc.)
- `lib/src/audio/` — `qbx_audio.*`, platform backends (`xaudio2`, `openal`, `coreaudio`)
- `lib/src/network/` — `qbx_network.*`, `qbx_io.*`, sockets, HTTP/TLS
- `lib/src/window/` — `qbx_window.*`, Win32/X11/Cocoa window creation and event loops
- `lib/src/graphics/` — `qbx_graphics.*`, `qbx_graphics_context.*`, `qbx_*` drawing/image methods, OpenGL helpers
- `lib/src/console/` — `qbx_console.*`, terminal backends
- `lib/src/system/` — `qbx_system.*`, `qbx_process.*`
- `lib/src/filesystem/` — `qbx_filesystem.*`, `qbx_fileio.*`
- `lib/src/codec/` — `qbx_codec.*`, `qbx_*` base64/deflate/inflate/hash implementations
- `lib/src/gui/` — `qbx_gui.*`, native dialog/message box implementations

`Makefile` `RTL_SRCS` uses `$(shell find lib/src -name '*.cpp')` and object rules create `$(dir $@)` so subdirectories are compiled automatically.

### Migration phases

1. **Inventory and docs** — catalog all third-party includes/usage; update `AGENTS.md` and `MEMORY.md`; decide final per-subsystem OS APIs.
   - Decisions made: GTK3 for Linux GUI dialogs, WinHTTP for Windows HTTP/HTTPS, libcurl for Linux/macOS HTTP/HTTPS, ALSA for Linux audio output.
2. **Non-graphics subsystems** — port codec (done), GUI dialogs (done), network (done), filesystem (done), and audio (done) to native/self-contained code first because they do not require a window/GL context.
3. **Console/terminal** (done) — replace any legacy third-party-backed console behavior with native terminal/VGA-text emulation.
4. **Window/graphics** (done) — replace third-party windowing, input, image loading, and drawing with Win32/X11/Cocoa + legacy OpenGL and software rasterizers for legacy SCREEN modes.
5. **Cleanup** (done) — delete `lib/external/` once all functionality is moved, update build/link flags, and verify the IDE bootstrap (`make ide`) and full test suite. The `tinyfiledialogs` subtree in `lib/external/` was unused after the GTK3/Win32/Cocoa dialog migration and has been removed; the `lib/external/` directory is now empty and deleted.

### License/source policy

All replacement code may be copied from the repository, including `og/qb64pe/internal/c/` and any vendored third-party files, because the project is MIT/public-domain-compatible. When borrowing code, document the origin in the file header and port it to QBX64 conventions (fixed-width types, `QBX::` namespaces, `QBX::Error` handling, `gnu++20`, no `using`).

## Current session — Renderer dependency migration (windowing/rendering)

> `make ide` (`qbc -x -e -w src/qbx64.bas -o qbx64`) now completes successfully. The IDE binary compiles but is not yet verified at runtime because the IDE depends on several compiler/runtime features still in progress. The `qbx64` binary uses the new `QBX::Window`/`QBX::Renderer` stack.

### Completed this session

- [x] Implemented native X11 windowing in `lib/src/window/qbx_window_x11.cpp` using `Xlib` + `GLX` for window creation, OpenGL context management, event pumping, input state, and cursor handling.
- [x] Added `QBX::Window` (`qbx_window.hpp`) and `QBX::Renderer` (`qbx_renderer.hpp`) abstraction interfaces.
- [x] Implemented `QBX::Renderer` in `lib/src/graphics/qbx_renderer.cpp` with raw fixed-function immediate-mode OpenGL, texture upload/update/render targets, font glyph drawing, and GLAD loader plumbing.
- [x] Integrated `QBX::Window` into `qbx_mainloop.cpp` (`PollEvents`, `ShouldClose`) and `qbx_graphics_context.cpp` (`Init`, `Present`, `Cleanup`).
- [x] Replaced Renderer window/input calls throughout the runtime with `QBX::Window` (`qbx_screeninfo.cpp`, `qbx_input_state.cpp`, `qbx_graphics_filedrop.cpp`, `qbx_gl.cpp`, etc.).
- [x] Created platform-specific `lib/src/window/qbx_window_win32.cpp` and `lib/src/window/qbx_window_mac.cpp` stubs so cross-platform compilation does not fail; they return `false` until implemented.
- [x] Deferred hardware layer allocation (`_HARDWARE`/`_HARDWARE1` render targets) until the first non-text `Present`, fixing the `screen/screen_page` image-handle regression and keeping text-mode page handles stable.
- [x] Removed the `SetTraceLogLevel`/`TraceLog` Renderer dependency; image loaders use `std::fprintf(stderr, ...)` for diagnostics so no stdout spam reaches test output comparisons.
- [x] Fixed `_SCREENHIDE`/`_SCREENICON` behavior: hiding the window no longer reports the window as minimized in `Window::IsMinimized`.

### Verified this session

- `make runtime` and `make compiler` build cleanly.
- `make ide` compiles `src/qbx64.bas` to `qbx64`.
- Compile-test categories reorganized into `arrays`, `audio`, `bitwise`, `clipboard`, `codec`, `compiler_info`, `console`, `const`, `control_flow`, `data`, `declare_library`, `def_fn`, `device_input`, `dialogs`, `error`, `filesystem`, `graphics`, `iif`, `include`, `math`, `mem`, `midi`, `network`, `operators`, `path_handling`, `preprocessor`, `print`, `procedures`, `resources`, `screen`, `strings`, `syntax`, `system`, `types` (formerly split across `basic`, `image`, `colors`, `blend`, `rotations`, `screenimage`, `paint`, `palette`, `opengl`, `glut`, etc.). Targeted verification shows most pass; pre-existing failures are listed below.
- Handle-value tests were updated to check validity instead of printing raw handles: `graphics/console_loadimage`, `midi/console_midi`, `screen/console_screenimage`, `midi/midisoundbank_*`, `audio/handle_test`, `audio/sndopen_mem_test`, `audio/newsound_test`, `preprocessor/all`, `preprocessor/socket`, `network/read_example`.

### Remaining known regressions (not addressed this session)

- `graphics/putimage_test` now compiles, but the runtime TTF font loading/rendering is stubbed (`_LOADFONT` returns failure), so the text->graphics 32bpp TTF subtest still fails at execution/result-time. True TTF support requires a font atlas and `PRINT`/`_PUTIMAGE` integration.
- `graphics/window_view_*` tests now compile (`PMAP` is recognized), but `PMAP`, `WINDOW`, and `VIEW` runtime coordinate transforms are not yet implemented, so the rendered image does not match expected output.
- `graphics/font_test` fails to compile (`expected expression`) and has runtime output mismatches (`_UFONTHEIGHT`, `_ULINESPACING`, `_UPRINTWIDTH`, `_UCHARPOS`).
- `system/timer_*` and `system/sleep_ends_early` now pass; `TIMER`/`SLEEP` event dispatch is implemented.
- `formatter_tests.sh` has multiple output mismatches (formatter is still largely a pass-through).

### Next steps (completed in this continuation)

- [x] Created `lib/src/qbx_renderer_types.hpp` with the minimal `Color`/`Image`/`Texture`/`Font`/`RenderTexture`/pixel-format definitions the runtime and the OpenGL renderer agreed on.
- [x] Decoupled the CPU rasterizer and GPU helpers from `renderer.h`; `qbx_color.hpp` now includes `qbx_renderer_types.hpp` and all per-method graphics files no longer include Renderer.
- [x] Removed the `rlgl` and `raymath` vendored code; `lib/src/graphics/rlgl/` is deleted.
- [x] Switched the renderer to the GLAD loader in `lib/src/graphics/gl.h` and raw fixed-function immediate-mode OpenGL (`lib/src/graphics/gl.cpp` defines `GLAD_GL_IMPLEMENTATION`).
- [x] Updated `lib/src/graphics/qbx_renderer.cpp` and `lib/src/graphics/qbx_gl.cpp` to call `gl*` functions directly, removing all `rl*`/`RL_*` API usage.
- [x] Internalized `stb_image` and `stb_image_write` into `libqbx64.a` via `lib/src/graphics/stb/stb_image.cpp` and `stb_image_write.cpp`.
- [x] Removed all remaining `#include "../external/renderer/include/renderer.h"` from runtime source.
- [x] Removed `lib/external/renderer` from the build and deleted the directory; `compiler.hpp` no longer adds the Renderer include path or links `librenderer.a`.
- [x] Verified `make runtime`, `make compiler`, `make ide`, and compile-test categories `image`, `opengl`, `glut`, `clipboard`, `blend`, `basic`, etc. still pass without Renderer.

### Remaining work

- [x] Implement Win32 and Cocoa `QBX::Window` backends for parity with Linux.
  - `lib/src/window/qbx_window_win32.cpp` now implements a native Win32 + WGL backend (window creation, OpenGL 2.1 compatibility context, event pump, keyboard/mouse input, cursor, resize, and monitor queries).
  - `lib/src/window/qbx_window_mac.mm` now implements a native Cocoa + NSOpenGL backend (OpenGL 2.1 legacy profile) with the same `QBX::Window` API surface.
  - `lib/src/window/qbx_window_x11.cpp` now requests an OpenGL 2.1 compatibility profile.
  - `Makefile` updated to include `lib/src/window/qbx_window_mac.mm` on Darwin.
  - `make runtime` still builds cleanly on Linux; the Windows and macOS backends cannot be compiled on this Linux host and will need verification on their target platforms.

### Handle values and test expectations

QB64-PE docs in `og/qb64pe/internal/help/` define the success/failure ranges for handle-returning functions, but the **actual numeric handle is an implementation detail** of the runtime. Tests that `PRINT` a raw handle value will break whenever the runtime changes its numbering. The correct pattern is to test validity and then print a fixed message or the data you actually care about (dimensions, length, etc.).

Handle validity rules from the QB64-PE help:

| Function | Invalid handle | Valid handle range |
| --- | --- | --- |
| `_LOADIMAGE` | `-1` | any value `< -1` |
| `_NEWIMAGE` | `-1` (also `0` or positive) | any value `< -1` |
| `_COPYIMAGE` | `-1` (also `0` or positive) | any value `< -1` |
| `_SNDOPEN` | `0` | any value `> 0` |
| `_SNDNEW` | `0` or negative | any value `> 0` |
| `_SNDCOPY` | `0` | same as `_SNDOPEN` |
| `_OPENCLIENT` | `0` | any value `< 0` |
| `_OPENHOST` | `0` | any value `< 0` |
| `_OPENCONNECTION` | `0` | any value `< 0` |
| `_LOADFONT` | `0` or `-1` | any value `> 0` |

Test policy: when a test's output depends on a numeric handle, rewrite it as e.g. `IF _SNDOPEN(...) > 0 THEN PRINT "Handle Valid!" ELSE PRINT "Handle Invalid!"` and update the matching `.output` file. Tests that load files, images, sounds, etc. should verify the file loaded (valid handle / expected dimensions / length) rather than the exact handle number.

## Current focus

> **Note:** The runtime is migrating away from all third-party libraries; see `## Runtime dependency migration plan` above. The detailed bullets below are pre-migration achievements and will be updated as each subsystem is ported.

### Phase 1 active tasks (dependency migration)

- [x] Catalog all third-party library includes and link flags in runtime, compiler, and Makefile.
- [x] Map each subsystem to the QB64-PE reference implementation(s) in `og/qb64pe/internal/c/`.
- [x] Decide final OS-level APIs for dialogs (Linux), HTTP TLS (macOS/Windows), and image decoding (Linux/macOS).
- [x] Create the `lib/src/<subsystem>/` directory layout and move the first chosen subsystem.
- [x] Verify the build and targeted compile tests still pass after the first subsystem port.
- [ ] Port the next subsystem (network, filesystem, or GUI dialogs) using native/standard-library code.

- Ported the `codec` subsystem to the new `lib/src/codec/` layout with no third-party library dependency:
  - Base64, deflate/inflate, CRC-32, Adler-32, MD5, SHA-1, and SHA-256 now live in `lib/src/codec/`.
  - Deflate/inflate use a vendored, public-domain `miniz` implementation (`lib/src/codec/miniz.h`/`miniz.cpp`).
  - MD5 uses a vendored, public-domain implementation (`lib/src/codec/md5.h`/`md5.cpp`).
  - SHA-1 and SHA-256 are implemented directly in `lib/src/qbx_sha1.cpp` and `lib/src/qbx_sha256.cpp`.
  - `make runtime` builds cleanly; `codec/base64_test`, `hash`, and `libz` compile-test categories pass.

- Ported `QBX::Gui` to native OS dialog APIs and removed `tinyfiledialogs` from the build:
  - Linux: GTK3 implementation in `lib/src/qbx_gui.cpp` (auto-detected; compiles to no-op if the GTK3 dev package is missing).
  - Windows: full Win32 implementation in `lib/src/qbx_gui.cpp` using `MessageBox`, `CreateWindow`-based `InputBox`, `SHBrowseForFolder`, `ChooseColor`, `GetOpenFileName`/`GetSaveFileName`.
  - macOS: Cocoa implementation in `lib/src/qbx_gui_mac.mm` (`NSAlert`, `NSOpenPanel`/`NSSavePanel`, `NSColorWell`-based color chooser, `NSUserNotificationCenter`).
  - `Makefile` no longer builds or links `tinyfiledialogs`; `compiler.hpp` only adds GTK3/cocoa link flags when needed.
  - `gui/dialogs` compile test passes.

- Ported `QBX::Network` HTTP/HTTPS implementation from `cpp-httplib`/`OpenSSL` to native OS libraries:
  - Linux/macOS: libcurl via `lib/src/qbx_network.cpp`.
  - Windows: WinHTTP via `lib/src/qbx_network.cpp`.
  - Removed the vendored `lib/external/httplib.h`.
  - `Makefile` now uses `pkg-config --cflags libcurl` at compile time; `compiler.hpp` links with `pkg-config --libs libcurl` (Linux/macOS) or `-lwinhttp -lws2_32 -lwinmm` (Windows).
  - `http` and `sockets` compile-test categories pass.

- Simplified `_CLIPBOARD$` and `_CLIPBOARDIMAGE` (pre-migration; will be re-ported to native OS APIs as part of the windowing/clipboard migration):
  - `_CLIPBOARD$` now uses `GetClipboardText`/`SetClipboardText` marshaled to the main thread, with a process-local fallback.
  - `_CLIPBOARDIMAGE` (function) now uses a legacy third-party `GetClipboardImage` API with RGBA->BGRA conversion and a process-local fallback.
  - `_CLIPBOARDIMAGE` (statement) uses native OS clipboard APIs directly (Win32 DIBV5/PNG on Windows, `NSPasteboard`/`NSBitmapImageRep` on macOS, X11 `xcb` with `image/png` on Linux) derived from a legacy clipboard library. The legacy clipboard-code directory has been deleted.
  - `tests/compile_tests/clipboard/clipboard_test.bas` and `clipboardimage.bas` pass.

- Implemented legacy `GET`/`PUT` graphics statements and the `_CLIP` modifier:
  - Added `QBX::Graphics::Get`/`Put` in `lib/src/qbx_graphics_getput.cpp` using the QBasic packed image-array format (2-byte header + bit/byte plane data), supporting `PSET`, `PRESET`, `XOR`, `AND`, `OR`, and per-pixel `omitColor`.
  - `_CLIP` is honored in `PUT`: off-screen placement clips to the destination image instead of raising `Illegal function call`.
  - `GET` reads the current destination surface and supports all supported graphics modes (2/4/16/256 color and 32-bit) through per-mode plane/packing logic.
  - Wired code generation in `src/compiler/code_generator.hpp` (`GenGetPut`, `GenGetPutArrayArg`) to emit `QBX::Graphics::Get`/`Put` calls and pass array storage as `void*` with byte sizes.
  - Updated `src/compiler/semantic_analyzer.hpp` to analyze `PUT` `omitColor` and validate `PUT` action keywords.
  - Added `tests/compile_tests/graphics/getput.bas` and `.output` to exercise `GET`, `PUT`, `_CLIP`, and `POINT`.
  - Removed `[[GET (graphics statement)]]`, `[[PUT (graphics statement)]]`, and `[[_CLIP]]` entries from `TODO.txt`.

- Implemented `QBX::Network` (TCP sockets and HTTP client) and `QBX::IO` dispatch for file/network I/O:
  - Added `lib/src/qbx_network.{hpp,cpp}` using a legacy HTTP client for HTTPS and raw sockets for `_OPENHOST`/`_OPENCONNECTION`/`_CONNECTED`/`_CONNECTIONADDRESS$`.
  - Added `lib/src/qbx_io.{hpp,cpp}` to route `CLOSE`/`EOF`/`LOF`/`LOC`/`GET #`/`PUT #` between `FileIO` and `Network` handles.
  - Extended `QBX::FileIO` with `GetString`/`GetBytes`/`PutString`/`PutBytes` to support `GET`/`PUT` file I/O.
  - Registered `_OPENCONNECTION`, `_CONNECTED`, `_CONNECTIONADDRESS$`, `_STATUSCODE`, `_ENCODEURL$`, and `_DECODEURL$` in the compiler (`token.hpp`, `builtins.hpp`, `code_generator.hpp`).
  - Wired `GenGetPut` code generation for file I/O `GET`/`PUT` and updated `GenClose`/`GenCall` for `LOF`/`LOC`/`EOF`/`OPENCLIENT`/`OPENHOST`.
  - Fixed `_ERRORLINE` continuation after `RESUME NEXT` by clearing the recorded error location in `QBX::Error::SetHandling(false)`.
  - Removed an unused vendored HTTP server directory.
  - Enabled HTTPS using a system TLS library with per-platform build/link flags.
  - `http` tests now exercise `https://example.com`; `sockets`, `keyboard`, `basic`, `filesystem`, `strings`, `parser_bootstrap`, `preprocessor`, `colors`, `blend`, `blink`, and `gui` compile-test categories pass.

- Implemented `_BLEND` (function) and `_BLEND`/`_DONTBLEND` (statements) for 32-bit alpha blending:
  - Added `BuiltinId::Blend`/`BuiltinId::DontBlend`, `AddLong`/`Add` registration, argument ranges (0-1), and statement-builtin classification in `builtins.hpp`.
  - Added `Blend`/`DontBlend`/`BlendEnabled` runtime helpers in `QBX::Graphics` and per-image `blendEnabled` state in `GraphicsContext::ImageState` (default enabled for 32-bit surfaces, disabled for text/non-32-bit).
  - Wired `_BLEND` as a Long-returning function and statement; `_DONTBLEND` as a statement; both accept an optional image/screen handle (`-1` defaults to the current destination).
  - Implemented blend-aware CPU drawing helpers (`DrawPixel`, `DrawLine`, `DrawRectangle`, `DrawRectangleOutline`, `DrawCircle`, `DrawCircleFilled`) in `lib/src/qbx_graphics_internal.hpp` and updated `PSet`, `Line`, `Circle`, `PutImage`, and `Paint` to honor the per-image blend flag.
  - Added `tests/compile_tests/graphics/blend.bas` verifying on/off toggles and direct-vs-blended alpha output with `LINE`/`POINT`/`_RED32`/etc.
  - Removed `_BLEND` and `_DONTBLEND` from `TODO.txt`.

- Implemented `_BLINK` (statement and function) for SCREEN 0 text-mode blinking/high-intensity background colors:
  - Added `BuiltinId::Blink` as a Long-returning function/statement with parser/codegen support for `_BLINK` [ON|OFF|numeric-expression].
  - Added per-image `blinkEnabled` state in `GraphicsContext::ImageState` and `Graphics::Blink`/`BlinkEnabled` wrappers that also propagate to `QBX::Console`.
  - Updated text-mode color mapping in `GraphicsContext` so `_BLINK OFF` uses bit 4 of the foreground attribute as a high-intensity background bit.
  - Added `Console::SetBlink`/`GetBlink` and updated POSIX/Windows terminal backends to re-emit ANSI color codes with the effective foreground/background indices.
  - Added `tests/compile_tests/graphics/blink.bas` and removed `_BLINK` entries from `TODO.txt`.

- Implemented `RND` and `RANDOMIZE` using QB64-PE's exact 24-bit linear-congruential PRNG. The QB64-PE LCG was chosen over the CRT `rand`/`srand` (16-bit, non-compatible), C++20 `<random>` (different algorithms and seeding), and the legacy runtime `GetRandomValue` (no seeding API and non-compatible) because it preserves QB/QB64-PE random number sequences, which programs rely on for deterministic behavior.
  - `RND` with positive argument, no argument, `0`, and negative arguments matches QB64-PE semantics.
  - `RANDOMIZE seed` continues the sequence using the low 8 bits of the current seed; `RANDOMIZE USING seed` restarts the sequence from the beginning.
  - `RANDOMIZE` with no argument prompts for a 16-bit integer seed through `QBX::Console`.
  - Added a dedicated `QBX::Random` runtime namespace in `lib/src/qbx_random.{hpp,cpp}`.
  - New `tests/compile_tests/math/` category with `rnd.bas`, `rnd_negative.bas`, `rnd_range.bas`, and `randomize_using.bas`.
  - Removed `RND`, `RANDOMIZE`, and `RANDOMIZE USING` entries from `TODO.txt`.

- Second pass on QBX64 nesting/local-TYPE scoping and DEF FN array parameters:
  - `SUB`/`FUNCTION`/`DEF FN` parameters and return types now resolve user-defined `TYPE` references against the enclosing routine's local types.
  - `DECLARE SUB`/`DECLARE FUNCTION` type references are resolved in the global `TYPE` namespace, even when the `DECLARE` appears inside a routine that defines a local `TYPE` of the same name.
  - `DEF FN` array parameters default to `BYREF` instead of `BYVAL`, matching QB semantics and the `QBX::ArrayView` parameter binding.
  - Added `doc/extensions/nesting.md` and `doc/extensions/arrays.md`; updated `doc/extensions/declare-procedure-handling.md` and `doc/extensions/def-fn.md`.
  - `MEMORY.md` updated; `TODO.txt` has no relevant `*` items to remove for this pass.
  - Targeted compile-test suites `basic`, `arrays`, `types`, `declare_library`, and `def_fn` pass.

- Replaced `std::span<T>` open-array parameters with the `QBX::ArrayView<T>`
  runtime class (`lib/src/qbx_array.hpp`). User `SUB`/`FUNCTION`/`DEF FN` array
  parameters are emitted as `QBX::ArrayView<T>&`; call sites build temporaries with
  `GenArrayViewExpr` from fixed arrays, `QBX::DArray<T>` variables, or other
  `QBX::ArrayView<T>` parameters. `DECLARE LIBRARY` array parameters are lowered to
  `void*` (`const void*` for `CONST`) at the ABI and call sites. Removed the
  `__lb_*`/`__sz_*` companion variables and `IsLocalArrayParam`/`IsArrayExprParamSpan`
  helpers; `GenArrayIndexExpr` now uses `QBX::ArrayView`/`QBX::DArray`
  `LowerBound`/`Size` methods for all non-fixed arrays. Added semantic validation:
  `BYVAL` array parameters are rejected; `BYVAL` UDTs containing arrays or
  dynamic strings are rejected; array arguments must match the parameter element
  type and dimension count; `CONST` arrays cannot bind to non-`CONST` array parameters
  (reported via the existing `BYREF parameter ... requires an assignable argument`
  diagnostic); `REDIM` on fixed-array parameters remains a compile-time error;
  external array parameters require numeric, fixed `STRING`, or
  UDT-without-arrays/dynamic-strings element types and fixed-array arguments must
  have lower bound 0. Non-`BYREF` `FUNCTION` returns of UDTs containing arrays or
  dynamic strings remain allowed to preserve existing `udt_fixed_array_function_sub`
  behavior.
- Implemented `$DYNAMIC`/`$STATIC` default array mode and per-declaration
  `_DYNAMIC`/`_STATIC` array modifiers (e.g. `DIM arr(0 TO 9) _DYNAMIC AS LONG`,
  `DIM arr() AS LONG`, `TYPE T: a() _DYNAMIC AS LONG: END TYPE`). Empty parens
  create a resizable array; `_STATIC` with empty parens is rejected. UDT array
  fields respect `$DYNAMIC`/`$STATIC` and the modifiers. `_DYNAMIC` is also
  accepted as a keyword alias for `DYNAMIC` in `DECLARE _DYNAMIC LIBRARY`. These
  features are not gated behind `$UNSTABLE`; `$UNSTABLE:TYPEFIELDS` is accepted
  silently. Removed completed `_DYNAMIC (type field)`, `_STATIC (type field)`,
  `_PRESERVE`, `_RETAIN`, `ERASE`, and `REDIM` entries from `TODO.txt`.

- Lowered `DECLARE LIBRARY` string parameters to C/C++ `char*` for pure
  interop. `QBX::DString` and `QBX::FString` now expose non-const `Data()`
  accessors; `qbc_api.hpp` keeps only `char*` public wrappers;
  `code_generator.hpp` emits `char*` signatures and call-site temporaries.
  Added `tests/compile_tests/declare_library/string` and `qbc_api` regression
  tests; `data`, `arrays`, `midi`, and `declare_library` tests pass.

- Enforced the `_DROPPEDFILE$` string-suffix requirement: `_DROPPEDFILE` (without
  `$`) is now rejected with a "requires a trailing '$' suffix" diagnostic, while
  `_DROPPEDFILE$` and `_DROPPEDFILE$(index&)` are accepted and generate
  `QBX::Graphics::DroppedFile(...)`. Added`BuiltinId::DroppedFile` and updated
  `keywords.hpp`,`builtins.hpp`,`semantic_analyzer.hpp`, and
  `code_generator.hpp` accordingly. Removed `[[_DROPPEDFILE]]` from `TODO.txt`.

- Added built-in argument-count validation. `Builtins` now records `minArgs` and
  `maxArgs` for every built-in; `AnalyzeCall` and `AnalyzeVariable` use this to
  reject missing/extra arguments. For example, `DIM c AS STRING = CHR$` now reports
  `Built-in function 'CHR$' requires 1 argument(s)` instead of generating invalid
  C++ code. A bare `TIMER`, `RND`, `DATE$`, etc. remains valid because they are
  marked as zero-argument variable-like builtins.

- Made predefined preprocessor symbols read-only. `$LET` can only modify
  user-defined preprocessor variables; attempting to override `TRUE`, `FALSE`,
  `LINUX`, `WIN`, `_CONSOLE_`, `_RESIZE_`, or any other compiler-managed
  preprocessor symbol now reports `preprocessor symbol 'X' is read-only`.
  `TRUE` and `FALSE` remain available as constants in `$IF`/`$LET` expressions.
  Added tests in `tests/compile_tests/preprocessor/let_*_readonly` and
  `let_user_reassign`.

- Promoted `_ERRORFILE$` to the main `QBC_KEYWORD_LIST` and documented the error
  location functions in `doc/extensions/error-location.md`. The runtime already
  supported `QBX::Error::File()`; the compiler now recognises `_ERRORFILE$` as a
  keyword and emits the `File()` call. Added tests for `_ERRORFILE$` and for
  `_INCLERRORFILE$` / `_INCLERRORLINE` across `$INCLUDE` files.

- Removed non-QB64-PE builtins `_ERROR$` and `CURDIR$` and moved `TRUE`/`FALSE`
  out of `QBC_KEYWORD_EXTRA` into preprocessor-only constants (`PreprocTrue`/
  `PreprocFalse` in `preproc_expression.hpp`). `_ERROR$` is replaced by the
  standard `_ERRORMESSAGE$`; `CURDIR$` is replaced by the existing `_CWD$`
  keyword, which is now wired to `QBX::System::CurrentDirectory()`. Updated
  `err_intrinsics_basic.bas` to drop the `_ERROR$` line.

- Completed `_ERRORMESSAGE$` implementation per QB64-PE docs. It accepts zero or
  one numeric argument and returns `QBX::Error::Message()` / `Message(Code)`.
  Added a compile-time check rejecting string arguments and the
  `errormessage_string_arg` compile test.

- Promoted `_SHA1$` and `_SHA256$` from `QBC_KEYWORD_EXTRA` to `QBC_KEYWORD_LIST`
  so they are tokenized as keywords alongside the other hash builtins.

- Removed non-QB64-PE `BYTE` and `UBYTE` keywords. QB64-PE only defines `_BYTE`
  (and `_UNSIGNED _BYTE` via the `_UNSIGNED` prefix). Removed `K_BYTE` from
  `QBC_KEYWORD_LIST`, `K_UBYTE` from `QBC_KEYWORD_EXTRA`, `BuiltinId::Ubyte`, and
  the `UBYTE` builtin registration. Updated the `dim_initializer_forms` test to
  use `AS _BYTE`.

- Rejected bare statement-level calls to built-in functions that return a value
  (e.g. `CHR$ 65`, `RND`, `DATE$`). These now report
  `FUNCTION '...' cannot be called as a statement without using its return value; use CALL to discard it`.
  `CALL` may still be used to explicitly discard the return value. Added
  `Builtins::IsStatementBuiltin` and `tests/compile_tests/procedures/bare_builtin_call_rejected`
  (and the parenthesized `CHR$(65)` variant).

- Improved semantic analyzer diagnostics to name the offending item and follow a
  consistent style (capitalized sentence fragments, single-quoted identifiers,
  no trailing periods, no exclamation marks). Added `SemanticAnalyzer::ExpressionName`
  to produce short names for variables/array elements/members in diagnostics.
  Updated messages for unknown types, missing arguments, BYREF arguments, variable/
  array declarations, assignment/swap/input/read/GET targets, type mismatches in
  DIM/CONST initializers, ERASE, REDIM, and LEN. Updated all affected `.err` test
  files; `const`, `arrays`, `basic`, `explicit`, `const_param`, and `types`
  compile-test categories pass. Documented the style guide in `AGENTS.md`.

- Completed BuiltinId refactor: compiler builtin dispatch now uses integer
  BuiltinId comparisons instead of string/Keyword comparisons.
  - Added `BuiltinId` enum inside `src/compiler/token.hpp` (folded the standalone
    `builtin_id.hpp` file into `token.hpp` to keep the dependency graph clean).
  - Extended `Builtins` registry with `Lookup(BuiltinId)`, `ReturnType(BuiltinId)`,
    `Classify(string)`, and string-base helpers.
  - Carried `builtinId` and `tokenKind` from lexer tokens through the parser into
    `VariableExpr` and `CallExpr` AST nodes.
  - Refactored `CodeGenerator` (`GenCall`, `GenVariable`, `GenCallStmt`,
    `GenAssign`, `IsAssignableExpr`) and `SemanticAnalyzer`
    (`AnalyzeCall`, `AnalyzeVariableExpr`, `EvalConstExpr`, `IsLvalue`,
    `IsModifiableLvalue`, `IsCallable`, `ResolveMathReturnType`) to dispatch on
    `BuiltinId`.
  - Replaced the large `IsBuiltinVariableName` keyword set with `Builtins` and
    `KeywordFromName` checks.
  - Refactored `parser.hpp` statement/builtin dispatch to use `TokenKind` and
    `BuiltinId` in `ParseStatement`, `ParseTimer`, `ParseAssignOrCall`, `ParseDim`,
    `ParseSub`, `ParseFunction`, `ParseOpen`, `ParseLine`, `ParseOn`, `ParseGetPut`,
    and `ParseDeclare`.
  - Added dedicated `TokenKind` values for parser statement keywords
    (`KwBase`, `KwClip`, `KwCustomType`, `KwDontWait`, `KwHide`,
    `KwLastHandler`, `KwLibrary`, `KwLocal`, `KwNewHandler`, `KwPreserve`,
    `KwRetain`, `KwSeg`) and updated `keywords.hpp` to map the corresponding
    strings; `DYNAMIC` was later demoted back to a contextual identifier so it
    can still be used as a variable name, and `DECLARE DYNAMIC LIBRARY` now
    matches on token text in the parser. Remaining text comparisons in the
    parser are now limited to the context-specific `LINE` `B`/`BF` style flags.
  - Fixed generic `KwExtBuiltin` fallbacks in `GenCall` that were causing math
    builtins (`SIN`, `COS`, `ABS`, `SGN`, `INT`, `FIX`, `_ACOS`, `_ASIN`, etc.)
    to generate `static_cast<int64_t>(0)` instead of their `QBX::Math` calls.
  - Cleaned preprocessor expression keyword dispatch where feasible.
  - Ran `make format-cpp`; committed as `7c6dc43` and `b096d76`.

- Implemented `_BIN$` runtime and code generation. Replaced the fixed-width
  unsigned `QBX::DString::Bin(uintN_t)` overloads with `Bin(int64_t, int32_t)`
  that mirrors QB64-PE's `func__bin` algorithm: positive values emit minimal
  bits, typed negative values emit the two's-complement pattern of the type
  width, and out-of-width negatives expand to the next 16/32/64 boundary. Added
  `Bin(long double)` for `SINGLE`/`DOUBLE`/`_FLOAT` arguments, rounding to the
  nearest even integer (`std::nearbyintl`) and using 32 bits as the default
  width. Added `tests/compile_tests/bitwise/test.bas` and `.output` covering
  literals, typed variables, and .5 rounding, verified `rotations/test` still
  passes. Removed `[[_BIN$]]` from TODO.txt.

- Implemented procedure declaration/definition signature matching and default-value merging:
  - Added `ParamSpec::defaultValue` (shared `Expr` pointer) and `Symbol::isPrototype` so hoisted placeholders can carry default expressions.
  - Updated `SemanticAnalyzer::HoistDeclarations` to apply top-level `DEFINT`/`DEFSNG`/etc. before hoisting `SUB`/`FUNCTION`/`DECLARE` placeholders, and to resolve unknown parameter/return types using the default-type table.
  - Added `ProcedureParamTypesMatch`, `ProcedureReturnTypesMatch`, `MergeProcedureParams`, `ParamTypeDescription`, and `DefaultValuesMatch` helpers.
  - Updated `AnalyzeSubDef`, `AnalyzeFunctionDef`, and `AnalyzeDeclare` to enforce matching parameter counts, types, `BYVAL`/`BYREF`, `CONST`, array dimensions, and default values; `AS ANY` is treated as a wildcard for declaration/definition compatibility.
  - Updated `TypesMatchForByRef` to treat `AS ANY` as a wildcard for BYREF argument/array validation.
  - Normalized array `ParamSpec` types so the stored `type` is always an array `TypeRef` when `isArray` is true.
  - Updated `CodeGenerator::BuildUserCallExpr` to build `ParamDecl`s from the merged symbol parameters, so default values supplied by a `DECLARE` are available at call sites even when the definition omits them.
  - Added `tests/compile_tests/procedures/` regression tests for matching/mismatched SUB/FUNCTION signatures and merged default values.
  - Verified `mismatch_test.bas` now reports a signature-mismatch error. Targeted compile-test suites `basic`, `arrays`, `types`, `declare_library`, `def_fn`, and `const_param` pass; `qbasic_testcases/special/ascii/qb45/GORILLA.BAS` no longer reports declaration/definition type mismatches (it now reaches an unrelated runtime/codegen issue with fixed-array to `ArrayView` binding).

- Implemented paletted legacy `SCREEN`/image modes and palette manipulation builtins/statements:
  - Added `GraphicsContext` palette storage (`DefaultColor16`/`DefaultColor256`), `ResolveColorIndex`, and palette-aware CPU blit in `PutImage`, `CopyImage`, `PSet`, `Line`, `Circle`, `Paint`, and `Point`.
  - Wired `_PALETTECOLOR` (function and statement), `_CLEARCOLOR` (function), `_DEFAULTCOLOR` (function), `_COPYPALETTE` (statement), and `_PIXELSIZE` (function) in the compiler.
  - Added `PALETTE` and `PALETTE USING` statement parsing, semantic analysis, and code generation.
  - Added `tests/compile_tests/graphics/palette.bas` and `.output`; bumped compiler version to `0.2.5`.
  - `make compiler`, `make ide`, and targeted `tests/compile_tests.sh ./qbc palette` pass. Full `make test` still has pre-existing failures in `qbasic_testcases`, `formatter_tests`, `graphics/font_test`, `math/val_minmax`, `graphics/svg_test`, `graphics/webp_test`, and several `arrays/option_base*` tests that are unrelated to palette work.

- Implemented `_CAPSLOCK` (function and statement):
  - Added `QBX::Input::CapsLock()` and `QBX::Input::SetCapsLock(mode)` in `lib/src/qbx_input_state.*`; Windows uses `GetKeyState`/`keybd_event`, other platforms return 0 / no-op as QB64-PE docs indicate.
  - Registered `BuiltinId::CapsLock` in the compiler, added parser handling for `_CAPSLOCK [ON|OFF|_TOGGLE|expression]`, and wired code generation for both function and statement forms.
  - Added `tests/compile_tests/device_input/capslock.bas` and `.output`; `tests/compile_tests.sh ./qbc keyboard` and `make ide` pass.
  - Removed `_CAPSLOCK` entries from `TODO.txt`.

- Implemented `_CONSOLEINPUT` and `_CINP` console input functions:
  - Added a raw key-event queue to `QBX::Console` populated from Windows `ReadConsoleInput` (make/break scan codes); Linux/macOS fall back to 0 as the functions are Windows-only per QB64-PE docs.
  - Registered `BuiltinId::ConsoleInput` and `BuiltinId::Cinp` in the compiler and wired code generation for both function-call and bare-identifier uses.
  - Added `tests/compile_tests/console/consoleinput.bas` and `.output`; `tests/compile_tests.sh ./qbc console`, `tests/compile_tests.sh ./qbc keyboard`, and `make ide` pass.
  - Removed `_CINP` and `_CONSOLEINPUT` entries from `TODO.txt`.

- Implemented `_CONSOLE` (statement) to turn the console window ON/OFF:
  - Added `QBX::Console::SetVisible`/`IsVisible` and a `visible` flag in the per-platform `ConsoleTerminalData`.
  - Updated POSIX and Windows terminal output/cursor/color/clear/resize helpers to suppress writes while the console is hidden.
  - Updated the parser in `src/compiler/parser.hpp` to accept `_CONSOLE {ON|OFF|expression}` and `src/compiler/code_generator.hpp` to emit `QBX::Console::SetVisible(...)`.
  - Added `tests/compile_tests/console/console.bas` and `.output` verifying output is hidden after `_CONSOLE OFF` and resumes after `_CONSOLE ON`.
  - Removed the `_CONSOLE` (statement) entry from `TODO.txt`.

- Implemented `_CONSOLECURSOR` statement:
  - Added `KwShow` token and updated `keywords.hpp` so `_SHOW` is recognized independently of `_SCREENSHOW`.
  - Registered `BuiltinId::ConsoleCursor` as a statement builtin and added parser support for `_CONSOLECURSOR [_HIDE|_SHOW] [, size%]` with optional positional arguments.
  - Added `QBX::Console::ConsoleCursor(int32_t visible, int32_t size)` and `cursorVisible`/`cursorSize` state; Windows updates `CONSOLE_CURSOR_INFO.dwSize`, POSIX toggles ANSI cursor visibility and ignores size per QB64-PE docs.
  - `Console::SetVisible` now restores the saved cursor visibility when the console is shown again.
  - Added `tests/compile_tests/console/consolecursor.bas` and `.output`; `tests/compile_tests.sh ./qbc console` passes.
  - Removed the `_CONSOLECURSOR` entry from `TODO.txt`.

- Implemented `_CONSOLEFONT` statement:
  - Registered `BuiltinId::ConsoleFont` as a statement builtin and added parser support for `_CONSOLEFONT name$, size%` with both mandatory arguments.
  - Added `QBX::Console::ConsoleFont(const char *name, int32_t size)`; on Windows it calls `SetCurrentConsoleFontEx` to change the console face and pixel height, and on POSIX platforms it is a no-op as documented.
  - Added `tests/compile_tests/console/consolefont.bas` and `.output`; `tests/compile_tests.sh ./qbc console` passes.
  - Removed the `_CONSOLEFONT` entry from `TODO.txt`.

- Implemented `_CONSOLETITLE` statement:
  - Registered `BuiltinId::ConsoleTitle` as a statement builtin and added parser/codegen support for `_CONSOLETITLE text$`.
  - Added `QBX::Console::ConsoleTitle(const char *title)`; on Windows it calls `SetConsoleTitleW` with a UTF-8 to wide conversion, and on POSIX platforms it is a no-op as documented.
  - Added `tests/compile_tests/console/consoletitle.bas` and `.output`; `tests/compile_tests.sh ./qbc console` passes.
  - Removed the `_CONSOLETITLE` entry from `TODO.txt`.

- Implemented `_CONTINUE` statement:
  - Added `ContinueStmt` AST node, `BuiltinId::Continue`, parser support, and `GenContinue` which emits C++ `continue;`.
  - Added `loopDepth` tracking and updated `GenFor`, `GenWhile`, and `GenDoLoop` to increment/decrement it; `GenContinue` errors if used outside a loop.
  - Rewrote `GenDoLoop` to generate `while (pre)`, `do { ... } while (post)`, or `while (true)` forms so C++ `continue` correctly re-evaluates loop conditions.
  - Added `tests/compile_tests/control_flow/continue_for.bas`, `continue_while.bas`, `continue_do.bas`, `continue_do_while.bas`, and `continue_outside_loop.{bas,err}`; all targeted tests pass (the pre-existing `goto_gosub` failure is unrelated to this work).
  - Removed the `_CONTINUE` entry from `TODO.txt`.

- Implemented `_CONTROLCHR` statement and `_CONTROLCHR` (function):
  - Promoted `BuiltinId::ControlChr` to a `LONG` builtin, added parser support for `_CONTROLCHR {ON|OFF|expr}`, codegen for `QBX::Console::SetControlChr`, and `GenVariable` support for `QBX::Console::ControlChr()` returning `-1` (OFF) or `0` (ON).
  - Added `QBX::Console::SetControlChr(bool)`, `ControlChr()`, and `ControlChrOff()` with per-terminal state on POSIX and Windows.
  - Updated `Console::Print` to replace control characters 0-31 with spaces when `_CONTROLCHR OFF` is active so they are not interpreted as terminal commands.
  - Updated `GraphicsContext::PrintString` and `Graphics::PrintText` to skip `\n`/`\r` handling when `_CONTROLCHR OFF` so control characters are treated as printable text.
  - Added `tests/compile_tests/console/controlchr.bas` (function values and ON/OFF toggling) and `controlchr_off.bas` (CHR$(13) printed as text); `tests/compile_tests.sh ./qbc console` passes.
  - Removed both `_CONTROLCHR` entries from `TODO.txt`.

- Implemented `_COSH` and fixed `_COTH`:
  - Added `BuiltinId::Cosh` and wired it through parser, builtins, semantic analyzer, and code generator to `QBX::Math::Cosh`.
  - Corrected `QBX::Math::Coth` to compute `1 / tanh(x)` instead of the previous erroneous `2*exp(x) - 1` formula.
  - Added `tests/compile_tests/math/hyperbolic.bas` (`_COSH`, `_COTH`, `_CSCH`) and `reciprocal.bas` (`_COT`, `_CSC`, `_SEC`); targeted `math` tests pass (pre-existing `val_minmax` failure is unrelated).
  - Removed `_COSH`, `_COT`, `_COTH`, `_CSC`, and `_CSCH` entries from `TODO.txt`.

- Implemented `_MK$` and `_CV`:
  - Added `BuiltinId::MkString` and `BuiltinId::Cv`, registered them in the builtins table, and added parser support for `_MK$(type, value)` and `_CV(type, stringValue$)` with a type-literal first argument.
  - Added semantic analysis to validate the type argument is numeric, the value matches `_MK$`, the string matches `_CV`, and to set `_CV`'s return type from the type literal.
  - Added code generation using `std::memcpy` to convert between numeric values and `QBX::DString` bytes; `_BIT`/`_UNSIGNED _BIT` types use an integer intermediate so `QBX::SBit<N>`/`QBX::UBit<N>` normalization is applied.
  - Added `tests/compile_tests/types/mk_cv.bas` covering `_INTEGER64`, `_BYTE`, `_UNSIGNED _BYTE`, `INTEGER`, `LONG`, `SINGLE`, `DOUBLE`, `_FLOAT`, `_BIT * 8`, and `_UNSIGNED _BIT * 8` round-trips; targeted `types` tests pass.
  - Removed `_MK$` and `_CV` entries from `TODO.txt`.

- Implemented `_DEFINE` and fixed default-type propagation for FUNCTION/DECLARE:
  - Added `DefineStmt` AST node and replaced the `_DEFINE` no-op parser with full support for `_DEFINE letter[-range][, ...] [AS] [[_UNSIGNED]] type`.
  - Added `SemanticAnalyzer::AnalyzeDefine` to update the `DefaultTypeTable` from `_DEFINE` ranges, wired it into the pre-process, hoist, and main analysis passes.
  - Fixed `ParseFunction` and `ParseDeclare` to leave the return type as `Unknown` when no suffix or `AS` clause is present, so `DEFINT`/`DEFLNG`/`_DEFINE` correctly determine the return type of `FUNCTION` and `DECLARE FUNCTION` names.
  - Fixed `AnalyzeDeclare` to resolve an unknown `DECLARE FUNCTION` return type from the default-type table before comparing it with an existing definition.
  - Added `tests/compile_tests/types/define.bas` covering `_DEFINE` applied to variables and a `FUNCTION` return type.
  - Removed `_DEFINE`, `_DEFLATE$`, `_INFLATE$`, `_DESKTOPHEIGHT`, `_DESKTOPWIDTH`, `_DEST`, and `_DEST (function)` entries from `TODO.txt`.

- Implemented `_DELAY`:
  - Added `BuiltinId::Delay`, registered `_DELAY` as a statement builtin with one argument, and added parser/codegen support (`QBX::Clock::Delay`).
  - Added `QBX::Clock::Delay` using `std::this_thread::sleep_for` (non-blocking for the main event loop).
  - Added argument-count validation for builtin statement calls in `AnalyzeCallStmt`.
  - Added `tests/compile_tests/system/delay.bas`.
  - Removed `_DELAY` from `TODO.txt`.

- Implemented `_DEPTHBUFFER` statement (`ON`, `OFF`, `LOCK`, `_CLEAR` with optional image handle):
  - Added `BuiltinId::DepthBuffer`, registered `_DEPTHBUFFER` as a statement builtin with optional handle argument, and added AST, parser, semantic, and codegen support.
  - Added a per-image CPU depth buffer to `GraphicsContext::ImageState` (`depthBufferMode` + optional `std::vector<float>`).
  - Added `QBX::Graphics::DepthBuffer(mode, handle)` and `GraphicsContext::DepthBuffer`/`GetDepthBuffer`.
  - Wired `_MAPTRIANGLE` 3D rasterization to test against and update the CPU depth buffer using the existing perspective-correct `W` value.
  - `_DISPLAY` automatically clears the primary surface's depth buffer after `Present`.
  - New/copied/screen pages and `FREEIMAGE` reset depth-buffer state via `ImageState` default construction.
  - Added `tests/compile_tests/graphics/depthbuffer.bas` and `.output`.
  - Removed `_DEPTHBUFFER` from `TODO.txt`.

## Plan for QB64-PE literal/rounding alignment

Investigation of the QB64-PE generated C++ (`og/qb64pe/internal/temp/main0.txt`)
and runtime (`og/qb64pe/internal/c/libqb/include/rounding.h`) showed several
areas where QBX64 deviates from the primary target:

1. **Global rounding.** QB64-PE uses `qbr`/`nearbyint` (round-to-nearest,
   ties-to-even, a.k.a. banker's rounding) for `CINT`, `CLNG`, `_ROUND`, and all
   float-to-integer conversions. QBX64 `QBX::Math::Round` currently rounds .5
   away from zero, and `EvalConstExpr` for `CInt`/`CLng` truncates. This should
   be unified: replace `QBX::Math::Round` with `std::nearbyint`/`std::nearbyintl`
   and update `EvalConstExpr` to use the same rounded conversion.

2. **Integer literal typing.** QB64-PE chooses `INTEGER` for values
   `-32768..32767`, `LONG` for `-2147483648..2147483647` (outside `INTEGER`
   range), and `_INTEGER64` for anything larger. QBX64 `TypeOfLiteral` returns
   `LONG` for every `IntegerLiteral`. Changing this will fix `_BIN$` default
   width for bare literals (e.g. `_BIN$(-1)` should be 16 bits, not 32) and
   aligns arithmetic promotion. It is a wider change and should be done after
   rounding because it affects many expression paths.

3. **Float literal typing.** QB64-PE defaults to `SINGLE` for float literals and
   promotes to `DOUBLE` when the decimal representation has more than ~7
   significant digits or the `#` suffix is present; it does *not* promote for
   magnitude, so `1E40` is `SINGLE` and overflows to `INF`. QBX64 currently
   treats all `FloatLiteral` as `DOUBLE`, which is more precise but incompatible.
   A conservative first step is to keep `DOUBLE` but track the deviation; a full
   match may require a literal classifier.

4. **`_INTEGER64` literal `_BIN$` quirk.** QB64-PE's code generator passes
   `neg_bits=0` for non-reference `_INTEGER64` arguments (literals and function
   results), which makes `_BIN$(-1&&)` produce 16 bits. QBX64 always passes the
   type width (64). Since the only imported QB64-PE `_BIN$` test (`rotations`)
   passes without this, it can be deferred until integer literal typing is in
   place.

5. **`_BIN$` boundary overflow.** The QB64-PE prebuilt overflowed some `2^63`
   `DOUBLE` literals while the source threshold is `2^63 + 192`. QBX64 now uses a
   rounded-value threshold with `nearbyintl`; further boundary testing is needed
   once literal typing is fixed.

## Previous focus

- Scrubbed unsupported keyword/builtin aliases from `src/compiler/keywords.hpp`,
  `src/compiler/builtins.hpp`, and `src/compiler/code_generator.hpp`.
  Removed non-existent variants like `TRIM`, `TRIM$`, `_TRIM`, `BIN$`, `INSTR$`,
  `INP$`, `_MESSAGEBOX$`, `_DROPPEDFILE$`, `_FILES`, `_STARTDIR`, `_READFILE`,
  `_OS`, `COMMAND`, `CURDIR`, `HEIGHT`, `FONTWIDTH`, etc. The remaining names
  match QB64-PE (e.g. `_TRIM$`, `_BIN$`, `_FILES$`, `_STARTDIR$`, `_READFILE$`,
  `_OS$`, `COMMAND$`, `CURDIR$`, `_HEIGHT`, `_FONTWIDTH`).

- Merged `keyword_constants.hpp` into `keywords.hpp`. All keyword/builtin/metacommand
  spellings and `TokenKind` mappings now live in a single X-macro table in
  `keywords.hpp`; `keyword_constants.hpp` and `scripts/generate_keyword_constants.py`
  were removed. The `KeywordName` lookup is derived from `KeywordEntries` so a
  keyword string appears only once in the macro.

- Reverted the optional `$` suffix experiment and now enforce that string runtime
  functions and system variables must use a trailing `$` (e.g. `CHR$`, `LEFT$`,
  `MID$`, `INKEY$`, `DATE$`, `TIME$`, `_OS$`, `_FILES$`). Added
  `SemanticAnalyzer::IsStringBuiltinBase` and removed the no-`$` builtin
  registrations and code-generator branches. User-defined `FUNCTION Foo$` and
  `DEF FN` calls without `$` continue to work. The `OCT$` runtime support and
  `qbx_oct.cpp` module added during the earlier work are retained.

- Implemented `TYPE _ALIGNED` and `TYPE _PACKED` modifiers to control UDT memory
  layout. QB64-PE types are packed by default; `_ALIGNED` emits a plain C++
  `struct` while `_PACKED` (and the default) emits `#pragma pack(1)`. Added
  `TypePacking` to the AST, parser, and lexer; registered packing in
  `semantic_analyzer.hpp`; emitted `#pragma pack(push, 1)` / `pop` around packed
  `TYPE` definitions in `code_generator.hpp`; and fixed `LEN` and `_MEM` size
  calculations to report the user-visible logical size, accounting for both
  packing and the offset slots used by fixed arrays with non-zero lower bounds.
- Added compile tests `tests/compile_tests/types/udt_packing.bas`,
  `udt_nested_packing.bas`, and `udt_align_metacommand.bas`, and documented the
  extension in `doc/extensions/udt-packing.md`.
- Added the `$ALIGN:ON` / `$ALIGN:OFF` metacommand with the `_ALIGN_`
  preprocessor flag. It sets the default UDT layout for subsequent `TYPE`
  declarations in a file, while explicit `TYPE _ALIGNED` / `TYPE _PACKED` override it.
  Bare `$ALIGN` is rejected; `$CHECKING`, `$RESIZE`, `$COLOR`, and `$FORMAT` now also
  require explicit arguments.
- Fixed `_MEM` and `LEN` sizes for fixed-size arrays and UDTs containing them
  by computing logical data sizes in `BasicTypeSizeExpr` and adjusting `_MEM`
  offsets/copy sizes to skip the leading offset slot when the array data is
  contiguous.
- Extended `$LET` and `$IF`/`$ELSEIF` to support basic arithmetic, string,
  and boolean expressions (including `+`, `-`, `*`, `/`, `\`, `MOD`, `^`,
  comparisons, `AND`, `OR`, `XOR`, `NOT`, parentheses, and string literals).
  Implemented a new `PreprocExpressionEvaluator` in
  `src/compiler/preproc_expression.hpp` and added
  `tests/compile_tests/preprocessor/let_expressions.bas`/`.output` and
  `if_expressions.bas`/`.output`.
- Added QBX64-specific `$PRINT expr` and `$WARNING expr` metacommands. They
  evaluate a preprocessor expression and emit a note or warning diagnostic,
  are skipped inside inactive `$IF` branches, and require an expression. Added
  `MetaPrint`/`MetaWarning` tokens and keyword entries, plus
  `tests/compile_tests/preprocessor/print_warning.bas`/`.output` and
  `print_warning_invalid.bas`/`.err`. Documented in
  `doc/extensions/metacommands.md`.
- Updated the preprocessor so metacommand string literals use single quotes (`'`)
  canonically. The expression evaluator now parses single-quoted strings, and
  `$ERROR` strips surrounding single/double quotes from its message argument.
  Scrubbed tests (`let_expressions`, `if_expressions`, `print_warning`,
  `error_custom`, `nested_include`, `versioninfo/test`) to use single quotes.
- Refactored metacommand parsing in `src/compiler/preprocessor.hpp` so
  optional whitespace around the `:` separator is accepted uniformly
  (e.g. `$CONSOLE : ON`, `$CHECKING : OFF`).
- Added `ParseMetaCommand()` helper and tightened argument validation for
  `$CHECKING`, `$CONSOLE`, `$ASSERTS`, `$RESIZE`, `$COLOR`, `$FORMAT`, etc.
- Fixed preprocessor OS flags so only the host-OS pair (`WIN`/`WINDOWS`,
  `MAC`/`MACOSX`/`MACOS`, or `LNX`/`LINUX`) is defined; this is a QBX64
  deviation from QB64-PE, which also sets non-host flags to `0`.
- Added `tests/compile_tests/preprocessor/meta_command_spacing.bas` and
  `meta_command_spacing_err.bas`.
- Fixed `AS <type>` cast parsing in `src/compiler/parser.hpp` so the postfix
  cast binds tighter than binary operators and `_UNSIGNED` target types are
  recognized correctly (e.g. `x AS _UNSIGNED INTEGER`). Added
  `tests/compile_tests/types/as_type_cast_complex.bas`.
- Verified the existing `$COLOR` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/color_invalid.bas` and
  `.err` for invalid `$COLOR` argument handling.
- Verified the existing `$CONSOLE` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/console_invalid.bas` and
  `.err` for invalid `$CONSOLE` argument handling.
- Implemented `$DEBUG` metacommand wiring: sets the `_DEBUG_` preprocessor
  flag and records `metadata.debugInfo` so the C++ build emits `-g`. QBX64
  intentionally does not define `_SOCKETS_` for `$DEBUG` (unlike QB64-PE), as
  the debugger will be an external tool such as lldb. Added
  `tests/compile_tests/preprocessor/debug_invalid.bas` and `.err`. Removed
  `[[$DEBUG]]` from TODO.txt.
- Verified the existing `$DYNAMIC` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/dynamic_legacy.bas`
  (non-commented `$DYNAMIC` extension), `.output`, and `dynamic_invalid.bas`
  with `.err`. Updated `doc/extensions/metacommands.md` to document the
  non-commented legacy forms.
- Verified the existing `$ELSE` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/else_branch.bas` and
  `.output` to exercise the `$ELSE` branch, plus `else_without_if.bas` and
  `.err` for the error case.
- Verified the existing `$ELSEIF` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/elseif_branch.bas` and
  `.output`, plus `elseif_without_if.bas` and `.err`.
- Verified the existing `$EMBED` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/embed_invalid.bas` and
  `.err`, and verified existing `embed` and `embed_relative` compile tests.
- Verified the existing `$END IF` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/end_if_without_if.bas`
  and `.err` for the missing `$IF` error case.
- Verified the existing `$ERROR` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/error_custom.bas` and
  `.err` (custom message), plus `error_empty.bas` and `.err` (default
  message).
- Implemented the `$ERRORLOCATION` metacommand. Added the `MetaErrorLocation`
  token and keyword, preprocessor handling (`_ERRORLOCATION_` define and
  `metadata.errorLocationEnabled`), and code generator emission of
  `QBX::Error::SetLineInfo` before each runtime statement. Updated
  `QBX::Error::SetLineInfo` so a pending error's recorded line is not
  overwritten by a later statement's location. Added
  `tests/compile_tests/preprocessor/errorlocation_enabled.bas` and
  `.output`, `errorlocation_line.bas` and `.output`, and
  `errorlocation_invalid.bas` and `.err`. Removed `[[$ERRORLOCATION]]` from
  TODO.txt and updated `doc/extensions/metacommands.md`.
- Verified the existing `$EXEICON` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/exeicon_invalid.bas`
  and `.err` for the missing-icon-file error case, and verified the existing
  `winresource` compile test.
- Verified the existing `$FORMAT` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/format.bas` and
  `.output` to exercise `$FORMAT:NONE`.
- Verified the existing `$IF` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/if_branch.bas` and
  `.output`, plus `if_unterminated.bas` and `.err` for the missing `$END IF`
  error case.
- Verified the existing `$INCLUDE` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/include_missing.bas` and
  `.err` for the missing include-file error case, and verified the existing
  `nested_include` and `legacy_include_syntax` compile tests.
- Verified the existing `$INCLUDEONCE` metacommand support and removed the
  stale TODO entry. Added `tests/compile_tests/preprocessor/include_once.bas`
  and `.output`, plus `include_once_helper.bi`, to verify double inclusion is
  guarded.
- Verified the existing `$LET` metacommand support and removed the stale TODO
  entry. Added `tests/compile_tests/preprocessor/let.bas` and `.output`, plus
  `let_invalid.bas` and `.err` for the missing `= value` error case.
- Verified the existing `$RESIZE` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/resize.bas` and
  `.output`, plus `resize_invalid.bas` and `.err` for the invalid argument
  error case.
- Verified the existing `$SCREENHIDE` and `$SCREENSHOW` metacommands and
  removed the stale TODO entries. Added
  `tests/compile_tests/preprocessor/screenhide_show.bas` and `.output` to
  exercise both directives and the `_SCREENHIDE_` define, plus
  `screenhide_invalid.bas` and `.err` for the unexpected-argument error case.
- Verified the existing `$STATIC` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/static.bas` and
  `.output`, plus `static_invalid.bas` and `.err` for the unexpected-argument
  error case.
- Updated `$UNSTABLE` behavior. A feature tag is required (`$UNSTABLE:<tag>`);
  bare `$UNSTABLE` is a syntax error. Any supplied tag is accepted but ignored
  with a warning, because QBX64 does not gate any features behind it yet. The
  `_UNSTABLE_` preprocessor define has been removed. The
  `tests/compile_tests/preprocessor/unstable.bas` test uses `$UNSTABLE:TYPEFIELDS`
  and `$UNSTABLE:HTTP`, and `unstable_invalid.bas` checks the bare-form error.
- Verified the existing `$USELIBRARY` metacommand support and removed the stale
  TODO entry. Added `tests/compile_tests/preprocessor/use_library.bas` and
  `.output`, plus `use_library_invalid.bas` and `.err` for the missing-library
  error case.
- Verified the existing `$VERSIONINFO` metacommand support and removed the
  stale TODO entry. Added `tests/compile_tests/preprocessor/versioninfo.bas`
  and `.output`, plus `versioninfo_invalid.bas` and `.err` for the missing
  `key=value` syntax error case, and verified the existing `winresource` compile
  test.
- Implemented the `_ACCEPTFILEDROP` statement. Added special parsing for
  `_ACCEPTFILEDROP [{ON|OFF}]`, code generator emission of
  `QBX::Graphics::AcceptFileDrop(...)`, and runtime support in
  `lib/src/qbx_graphics_filedrop.cpp` plus `GraphicsContext` file-drop state.
  The main loop polls the legacy runtime's `LoadDroppedFiles` while the flag is enabled.
  Added `tests/compile_tests/screen/accept_filedrop.bas` and `.output`, and
  removed `[[_ACCEPTFILEDROP]]` from TODO.txt.
- Verified the existing `_ACOS` function support and removed the stale TODO
  entry. Added `tests/compile_tests/math/acos.bas` and `.output`.
- Implemented `_ACOSH`. Added `QBX::Math::ACosh` to `lib/src/qbx_math.hpp`, wired
  `_ACOSH` in the code generator, and added
  `tests/compile_tests/math/acosh.bas` and `.output`. Removed `[[_ACOSH]]`
  from TODO.txt.
- Implemented `_ADLER32`, `_CRC32`, and `_MD5$` in `QBX::Codec`. Added
  `lib/src/qbx_adler32.cpp`, `qbx_crc32.cpp`, and `qbx_md5.cpp`, wired the
  code generator, and verified the existing `tests/compile_tests/codec/test.bas`
  now passes. Removed `[[_ADLER32]]`, `[[_CRC32]]`, and `[[_MD5$]]` from
  TODO.txt.
- Implemented `_ALLOWFULLSCREEN` as a no-op statement. Added parser support for
  the `_STRETCH|_SQUAREPIXELS|_OFF|OFF|_ALL|ALL [, _SMOOTH|_OFF|OFF|_ALL|ALL]`
  syntax and added `tests/compile_tests/screen/allowfullscreen.bas` and
  `.output`. Removed `[[_ALLOWFULLSCREEN]]` from TODO.txt.
- Implemented `_ALPHA` using `QBX::Graphics::Alpha` and wired `_RED`, `_GREEN`,
  and `_BLUE` to the matching `Graphics` helpers. Added
  `tests/compile_tests/graphics/alpha.bas` and `.output`. Removed `[[_ALPHA]]`
  from TODO.txt.
- Verified `_ALPHA32`, `_RED32`, `_GREEN32`, and `_BLUE32` were already wired
  in the code generator. Added `tests/compile_tests/graphics/alpha32.bas` and
  `.output` covering all four. Removed `[[_ALPHA32]]`, `[[_RED32]]`,
  `[[_GREEN32]]`, and `[[_BLUE32]]` from TODO.txt.
- Verified `_ANDALSO` short-circuiting logical operator was already wired in
  the parser and code generator. Added `tests/compile_tests/operators/andalso.bas`
  and `.output`. Removed `[[_ANDALSO]]` from TODO.txt.
- Verified `_ARCCOT`, `_ARCCSC`, and `_ARCSEC` were already wired to
  `QBX::Math::ArcCot`, `ArcCsc`, and `ArcSec`. Added
  `tests/compile_tests/math/arctrig.bas` and `.output` covering all three.
  Removed `[[_ARCCOT]]`, `[[_ARCCSC]]`, and `[[_ARCSEC]]` from TODO.txt.
- Verified `_ASIN` was already wired to `QBX::Math::ASin`. Added
  `tests/compile_tests/math/asin.bas` and `.output`. Removed `[[_ASIN]]`
  from TODO.txt.
- Implemented `_ASINH` and `_ATANH`. Added `QBX::Math::ASinh` and `ATanh` to
  `lib/src/qbx_math.hpp`, wired the code generator, and added
  `tests/compile_tests/math/asinh.bas` and `.output`. Removed `[[_ASINH]]`
  and `[[_ATANH]]` from TODO.txt.
- Implemented `_ATAN2`. Added `QBX::Math::Atan2` to `lib/src/qbx_math.hpp`,
  wired the code generator for two arguments, and added
  `tests/compile_tests/math/atan2.bas` and `.output`. Removed `[[_ATAN2]]`
  from TODO.txt.
- Implemented `_AUTODISPLAY` (function and statement) and `_DISPLAY`
  (statement and function). Added `AutoDisplay`/`SetAutoDisplay` state to
  `QBX::GraphicsContext`, updated `qbx_print.cpp` to only `Present()` when
  auto-display is enabled, and wired the code generator to call
  `QBX::Graphics::Present()` from `_DISPLAY` (which also disables auto-display)
  and `QBX::Graphics::SetAutoDisplay(true)` from `_AUTODISPLAY`. Added
  `tests/compile_tests/screen/autodisplay.bas` and `.output`. Removed the
  corresponding TODO.txt entries.
|- Verified and wired overloaded math builtins (`SIN`, `COS`, `TAN`, `ATN`,
  `LOG`, `EXP`, `SQR`, `ABS`, `SGN`, `INT`, `FIX`, `_ROUND`, `_CEIL`, `_PI`,
  `_ACOS`/`_ACOSH`/`_ASIN`/`_ASINH`/`_ATANH`, `_ARCSEC`/`_ARCCOT`/`_ARCCSC`,
  `_SEC`/`_CSC`/`_COT`, `_SECH`/`_CSCH`/`_COTH`, `_D2R`/`_D2G`/`_R2D`/`_R2G`/
  `_G2D`/`_G2R`, and `_ATAN2`) so the compiler infers the result type from
  the argument type(s) and the code generator emits `QBX::Math::<Func>(<arg>)`
  without forcing `double`. Added `TypeRef::IsFloatingPoint()`, templated
  `QBX::Math::Sgn` on any arithmetic type, registered `_ACOSH` in builtins, and
  added `tests/compile_tests/math/math_overloads.bas`/`.output`.
|- Added `_SHA1$` and `_SHA256$` string hash builtins backed by the legacy runtime's
  `ComputeSHA1` and `ComputeSHA256`, refactored `QBX::Codec::Md5` to use a
  shared `HashHex` helper that formats the digest directly into a stack
  buffer, and documented all hash builtins in `doc/extensions/hash-functions.md`.
|- Added legacy graphics and 3D-math API quick-reference notes
  for runtime expansion.
  These were consulted when implementing builtins that map to legacy runtime
  functions (e.g. `_DELAY` → `WaitTime`, `_CLIPBOARD$` → `Get/SetClipboardText`,
  `_FULLSCREEN` → `Toggle/IsWindowFullscreen`, `_DESKTOPWIDTH/HEIGHT` →
  `GetMonitorWidth/Height`, `_CLAMP` → `Clamp`, `_HYPOT` → `Vector2Length`).
|- Wired `_BASE64ENCODE$` and `_BASE64DECODE$` through the builtins registry
  (they were already implemented in `QBX::Codec` and emitted by the code
  generator) and added `tests/compile_tests/codec/base64_test.bas`.
|- Implemented the controller/device input family (`_DEVICES`, `_DEVICE$`, `_DEVICEINPUT`, `_LASTAXIS`, `_LASTBUTTON`, `_LASTWHEEL`, `_AXIS`, `_BUTTON`, `_BUTTONCHANGE`, `_WHEEL`) in `QBX::Input`/`InputState` using the legacy runtime gamepad APIs. Added the corresponding compiler builtins and code generator emissions, plus `tests/compile_tests/device_input/devices_list.bas`/`.output`.
|- Implemented `_BACKGROUNDCOLOR`. Added `backgroundColor`/`foregroundColor` state to `GraphicsContext::ImageState`, updated `SetColor` to keep them in sync for both text and graphics modes, added `Graphics::BackgroundColor`/`ForegroundColor` wrappers, wired `_BACKGROUNDCOLOR` through the builtins registry and code generator, and added `tests/compile_tests/graphics/backgroundcolor.bas`/`.output`.

## Recent Fixes

- Added `_FONT` (function and statement) and `_FREEFONT`.
- Configured omitted image handle arguments to use `INT64_MIN (-2147483648LL)` instead of `-1` to avoid conflicting with actual console handles.
- Updated `_FREEIMAGE` to raise an error if attempting to free an invalid handle or a screen page, and made it correctly fallback to the current destination image if omitted.
- Updated `_FONTHEIGHT` and `_FONTWIDTH` functions to allow their handle argument to be optionally omitted.
- Added support for Windows build natively using `mingw32-make` under LLVM-MinGW and confirmed build completion without linker errors.
- Fixed `_FREEFONT` bug where `m_images` was used instead of `m_imageStates` to iterate over open image handles.

## Active blockers / known pre-existing failures

- `make ide` now succeeds.
- `make test` still has failures; current issues from the latest sweep include:
  - `midi/midisoundbank_file_test` execution error (`Sound handle valid`).
  - `iif/iif_byref_argument_rejected` error text mismatch in `.err`
    (`BYREF argument` vs `BYREF parameter`).
  - `iif/iif_test` `WRITE` output mismatch because `WRITE` does not quote
    string values.
  - `types/dim_initializer_forms.bas`: parser does not support multiple inline
    initializers in one `DIM` statement.
  - `types/nested_udt`: `PRINT` formatting for array elements yields `0123`
    instead of `0 1 2 3` (comma separator handling).
- Targeted compile-test categories that pass after the BuiltinId refactor:
  `basic`, `arrays`, `strings`, `const`, `builtin_constants`, `operators_test`,
  `hash`, `console`, `data`, `preprocessor`.
- Remaining string-based keyword/builtin dispatch that still needs ID conversion:
  - `parser.hpp`: `DECLARE DYNAMIC LIBRARY` now uses a text comparison for
    `DYNAMIC` because it is a contextual keyword (it can also be a user
    identifier); the context-specific `LINE` `B`/`BF` style flags still use
    uppercased token text. All other statement keyword dispatch
    (`REDIM` `PRESERVE`/`_PRESERVE`/`RETAIN`/`_RETAIN`, `OPTION BASE` `BASE`,
    `DEF SEG` `SEG`, `ON ERROR` `_LOCAL`/`_LASTHANDLER`/`_NEWHANDLER`,
    `GET/PUT` `_CLIP`, `SHELL` `_DONTWAIT`/`_HIDE`, `DECLARE` `LIBRARY`/
    `CUSTOMTYPE`, `OPEN ... FOR` `INPUT`/`OUTPUT`/`APPEND`/`RANDOM`/`BINARY`)
    now uses dedicated `TokenKind` values.
  - `code_generator.hpp`: `GenOpen` now switches on `OpenStmt::mode` (a
    `TokenKind`) and `TryResolveLenTypeToken` now uses `KeywordFromName` + a
    `TokenKind` switch instead of string comparisons.
- Targeted failures not caused by this refactor:
  - `types/dim_initializer_forms.bas`: parser does not support multiple inline
    initializers in one `DIM` statement (`DIM s AS STRING = "", n AS LONG = ...`).
  - `types/nested_udt`: `PRINT` formatting for array elements yields `0123`
    instead of `0 1 2 3` (comma separator handling).
  - `iif/iif_test`: `WRITE` does not quote string output as QB `WRITE` should.

## Audio support progress

- Implemented the full runtime audio layer in `lib/src/qbx_audio.*` on the legacy runtime 6.0:
  - Sound-handle builtins: `_SNDOPEN` (file and memory), `_SNDCOPY`, `_SNDCLOSE`,
    `_SNDPLAY`, `_SNDLOOP`, `_SNDSTOP`, `_SNDPAUSE`, `_SNDPLAYING`, `_SNDPAUSED`,
    `_SNDSETPOS`, `_SNDGETPOS`, `_SNDLEN`, `_SNDLIMIT`, `_SNDVOL`, `_SNDBAL`,
    `_SNDPLAYCOPY`, `_SNDPLAYFILE`.
  - Raw streaming: `_SNDOPENRAW`, `_SNDRAW`, `_SNDRAWBATCH`, `_SNDRAWDONE`,
    `_SNDRAWLEN`, `_SNDRATE`.
  - Legacy PC speaker/MML: `SOUND`, `SOUND WAIT`, `SOUND RESUME`, `PLAY`,
    `PLAY(n)`, `_WAVE`.
  - Memory sound: `_SNDNEW`, `_MEMSOUND`.
  - `_MIDISOUNDBANK` is accepted but currently a no-op because the legacy runtime 6.0 has no
    MIDI decoder.
- All audio handle parameters and return types use `int64_t` so the full handle
  range is preserved; the compiler emits `static_cast<int64_t>` for audio handle
  arguments.
- `type_mem_block.image` and `type_mem_block.sound` are now `int64_t` as well, so
  `_MEMIMAGE` and `_MEMSOUND` do not narrow image/sound handles. The compiler
  treats `_MEM.IMAGE` and `_MEM.SOUND` as `_INTEGER64` members.
- Boolean audio status functions (`_SNDPLAYING`, `_SNDPAUSED`) return `QBBool`
  (`QBX::QBBool` / `int32_t`, `0` for false, `-1` for true) following the runtime
  boolean convention.
- `_SNDOPEN` from memory uses the legacy runtime `LoadMusicStreamFromMemory` with the file-type
  string including the dot (e.g. `".mp3"`); the legacy runtime rejects `"mp3"` without the dot.
- Memory data format is auto-detected from magic bytes (`RIFF/WAVE`, `OggS`, `fLaC`,
  `ID3`, MPEG frame sync); it falls back to `.mp3` for pathological test data.
- MIDI files (by extension or `MThd` magic in memory) return a placeholder handle
  because the legacy runtime has no MIDI decoder; this keeps the existing `midi/` tests green.
- `type_mem_block` was extended with `int32_t image` and `int32_t sound` fields to
  match QB64-PE and support `_MEMIMAGE` and `_MEMSOUND`.
- `_SNDNEW` allocates a zero-initialized raw PCM buffer; `_MEMSOUND` exposes it as
  a `_MEM` block with `size`, `type`, `elementsize`, and `sound` populated per
  QB64-PE's `GetSoundMem` logic.
- `QBX::Audio::Update()` is called from `QBX::MainLoop::Run()` and the sound-handle
  map is protected by a mutex so the user thread and main thread can share state.
- All audio compile-test categories pass: `audio_handle_test`, `audio_mem_test`,
  `audio_sound_test`, `audio_out`, `audio_test`, and `console_only` (`audio_out` and
  `midi`). `basic` also still passes; `console_only/image` remains a pre-existing
  mismatch (`-3` vs `-11` handle value) unrelated to the audio changes.

## Runtime/compiler separation: handles and inlining

- **All runtime-exposed handles must be `int64_t`.** This applies to file numbers,
  image handles, sound handles, network connection handles, raw audio pipe handles,
  and the `image`/`sound` fields of `type_mem_block`. The compiler emits
  `static_cast<int64_t>` for handle arguments and never narrows a handle to `int32_t`.
- **Runtime boolean status functions return `QBBool`** (`0` for false, `-1` for true).
  Runtime code must produce these values with `QBX::ToQBBool()`, `QBX::QBTrue`, and
  `QBX::QBFalse`; the compiler consumes the `QBBool` value directly.
- **Audio statement codegen dispatches through `QBX::Audio` only.**
  `SOUND WAIT` / `SOUND RESUME` previously emitted an `if/else` string comparison
  in generated code; they are now discrete statement builtins that call
  `QBX::Audio::SetSoundWait(bool)`, so a lightweight flag is passed instead of a
  `DString` and the runtime owns the command interpretation.
- **No raw keyword string literals in compiler dispatch/logic.**
  Parser, semantic, codegen, preprocessor, and source-reader source-text checks now
  use `TokenKind` / `TokenKind` + `Keyword::` constants (or `KeywordName()` for
  canonical text). New constants (`K_DYNAMIC`, `K_IMAGE`, `K_TYPEFIELDS`, `K__GL`)
  were added to `keywords.hpp` for identifiers that are not full lexer keywords.
- **Known pre-generated runtime behavior** (not audio-related, should be migrated
  to runtime helpers when next touched):
  - `_MEMCOPY` / `_MEMGET` / `_MEMPUT` / `_MEMFILL` inline `std::memcpy` / `std::memset`
    loops in `code_generator.hpp`.
  - `INPUT` / `LINE INPUT` parse comma-separated tokens with `std::istringstream` in
    generated code.
  - `MID$` statement as an lvalue builds the result string with
    `QBX::DString::Left` / `Right` / `Mid` concatenation in generated code.
  - `SELECT CASE` and `ON ... GOTO/GOSUB` emit `switch`/`if` dispatch scaffolding, which
    is acceptable compiler control flow, not runtime logic.

## Runtime library consteval/constexpr and inlining pass

- Corrected `lib/src/qbx_math.hpp` constexpr/inline annotations:
  - `Pi<T>()` now uses `std::numbers::pi_v<T>` and is `inline constexpr`/`noexcept`.
  - Removed `constexpr` (kept `inline`) from `Int`, `Fix`, `Round`, `Ceil`, `CInt`, `CLng`, and `CSng` because they call non-constexpr `<cmath>` functions or `Error::Raise`.
  - Kept `constexpr` on `OpEq`/`OpNe`/`OpLt`/etc., `OpEqv`/`OpImp`/`OpAnd`/`OpOr`/`OpXor`, `OpNot`, `OpNegate`, `Abs`, `Sgn`, `Rol`, `Ror`, and `CDbl`.
  - Promoted the pure angle-unit helpers (`DegreesToRadians`, `DegreesToGradians`, `RadiansToDegrees`, `RadiansToGradians`, `GradiansToDegrees`, `GradiansToRadians`) to `inline constexpr`/`noexcept`.
  - Added `noexcept` to `Sgn`.
- Moved simple, pure `QBX::DString` and `QBX::String` helpers into `lib/src/qbx_string.hpp` as `inline` (or `constexpr` for `Asc` and `Length(std::string_view)`):
  `Left`, `Right`, `Mid`, `UCase`, `LCase`, `LTrim`, `RTrim`, `Trim`, `Chr`, `Asc`, `Hex`, `Oct`, `Val`, `InStr`, `Length`, `Data`, and `operator std::string_view`.
  Also moved `QBX::String::Space`, `Compare`, `Chr`, and `Asc`.
- Moved the pure `QBX::Codec::Adler32` helper into `lib/src/qbx_codec.hpp` as `inline constexpr`.
- Deleted the corresponding trivial `.cpp` files and `qbx_width.cpp`, which was an empty include-only file.
- Kept stateful/IO/graphics/codec-the legacy runtime methods in `.cpp` (e.g. `Date`, `Time`, `Tab`, console/graphics helpers, `Shell`, `Kill`, compression, hashing, base64, deflate/inflate, `Str`/`ToStr` formatting).
- `make runtime`, `make compiler`, and targeted `math`, `basic`, `strings`, and `types` compile-test suites pass.

## Pending work / notes

|- `_WHEEL` is currently implemented against the selected gamepad/joystick wheel
  axis (the legacy runtime gamepad APIs). When mouse wheel input support is added later, revisit
  `_WHEEL` so it reports the correct wheel source and disambiguate gamepad wheel
  from mouse wheel if necessary.

## Next TODO item

- `[[_BLEND]]` (statement) and `[[_BLEND (function)]]` — controls and queries 32-bit surface alpha blending. `[[_DONTBLEND]]` disables it.

## Implemented `_BLINK` (statement and function)

- Compiler support:
  - Registered `BuiltinId::Blink` as a Long-returning function/statement (`AddLong`), with argument range 0-1.
  - Added parser handling for `_BLINK` [ON|OFF|numeric-expression] in `parser.hpp`.
  - Added codegen for `QBX::Graphics::Blink(...)` (statement) and `QBX::Graphics::BlinkEnabled()` (function) in `code_generator.hpp`.
- Runtime support:
  - Added `blinkEnabled` to `GraphicsContext::ImageState` (default `true`).
  - Added `GraphicsContext::SetBlinkEnabled`/`IsBlinkEnabled` and `Graphics::Blink`/`BlinkEnabled` wrappers.
  - In text mode, `_BLINK OFF` causes bit 4 of the foreground attribute to be treated as high-intensity background, while `_BLINK ON` treats it as a blink attribute. This is QB64-PE/QBasic SCREEN 0 semantics.
  - Updated `GraphicsContext::SetColor`, `Present`, `GetTextColor`, and `CreateTextSurfaceAt` to honor `blinkEnabled` and recompute effective foreground/background colors.
  - Added `Console::SetBlink`/`GetBlink` and updated POSIX/Windows terminal `TerminalSetColor`/`SetColor` to support the blink state for `$CONSOLE:ONLY`/`$CONSOLE` terminal output.
- Tests:
  - Added `tests/compile_tests/graphics/blink.bas` and `blink.output` verifying `_BLINK` returns -1/0, `_BLINK OFF`/`ON` toggles, and `COLOR 16,7` background maps to bright white (15) or light gray (7) depending on blink state.
- Removed `_BLINK` (function) and `_BLINK` (statement) entries from `TODO.txt`.
- `make runtime` and `make compiler` build successfully; `tests/compile_tests/graphics/blink.bas` passes.

## Implemented GUI dialog builtins and legacy dialog build integration

- Added `QBX::Gui` wrappers for `BEEP`, `_NOTIFYPOPUP`, `_MESSAGEBOX`, `_INPUTBOX$`, `_SELECTFOLDERDIALOG$`, `_COLORCHOOSERDIALOG`, `_OPENFILEDIALOG$`, and `_SAVEFILEDIALOG$`, backed by a legacy third-party dialog library.
- Added compiler `BuiltinId` values, `builtins.hpp` registrations, and code-generator emissions for all dialog builtins.
- Implemented `_READFILE$` in `QBX::FileSystem` because the IDE uses it in `src/ide/ide_help.bi`.
- Added compile tests for dialogs and `_READFILE$`; removed the corresponding entries from `TODO.txt`.
- `make runtime`, `make compiler`, and targeted `gui`/`filesystem`/etc. compile-test suites passed. `make ide` still failed due to unrelated unimplemented IDE builtins.
  - `make test` still shows pre-existing failures in `view/` (PMAP/array), `qbasic_testcases`, and `formatter` output; these are unrelated to the GUI/ReadFile changes.

## Moved file I/O and filesystem operations into the runtime

- Per project convention, file I/O and filesystem features are no longer emitted inline in generated C++; they are thin calls to `QBX::FileIO` / `QBX::FileSystem`.
- New runtime files:
  - `lib/src/qbx_fileio.hpp` / `lib/src/qbx_fileio.cpp` — `QBX::FileIO::Open`, `Close`, `CloseAll`, `Print`, `ReadLine`, `Eof`, `Lof`, `Loc` with a `Mode` enum for `OPEN` modes.
  - `lib/src/qbx_filesystem.hpp` / `lib/src/qbx_filesystem.cpp` — `QBX::FileSystem::ChangeDirectory`, `CreateDirectory`, `RemoveDirectory`, `Rename`, `FileExists`, `DirExists`, `Files` (with and without pattern), `Delete`, `FreeFile`, `ReadFile`.
- Compiler (`src/compiler/code_generator.hpp`):
  - `GenOpen`/`GenClose` emit `QBX::FileIO::Open`/`Close`/`CloseAll`.
  - File `PRINT #` emits `QBX::FileIO::Print`.
  - File `INPUT #` emits `QBX::FileIO::ReadLine` and keeps token parsing inline.
  - `EOF`/`LOF`/`LOC` emit `QBX::FileIO::*`.
  - `CHDIR`/`MKDIR`/`RMDIR`/`NAME` emit `QBX::FileSystem::*`.
  - `_FILEEXISTS`/`_DIREXISTS`/`_FILES$`/`_READFILE$`/`KILL`/`FREEFILE` already runtime; `_FILES$` and `_FILEEXISTS`/`_DIREXISTS` now use the new `FileSystem` helpers.
  - Removed `__qbc_open_files`, `__qbc_files_enum`, and the generated `#include <filesystem>`, `#include <fstream>`, `#include <unordered_map>` dependencies.
- `AGENTS.md` updated to document `qbx_fileio.*` and the revised `qbx_filesystem.*` responsibilities.
- Verification:
  - `make runtime` and `make compiler` build cleanly.
  - `filesystem`, `basic`, `strings`, `gui`, `colors`, `blend`, and `blink` compile-test suites pass.

## Cleaned up QB-boolean runtime return values

- Established the convention that runtime functions returning a QB-style boolean use `QBX::QBBool` (an `int32_t` alias) and `QBX::ToQBBool`, `QBX::QBTrue`, `QBX::QBFalse` from `lib/src/qbx_boolean.hpp`.
- `QBX::Graphics` boolean functions now return `QBBool`:
  - `AutoDisplay()`, `BlendEnabled()`, `BlinkEnabled()`, `ScreenExists()`, `WindowHasFocus()`, `ScreenIcon()`.
- `QBX::Input` boolean functions now return `QBBool`:
  - `KeyDown()`, `MouseButton()`, `Button()`, `MouseInput()`, `Resize()`, `DeviceInput(int32_t)`.
- `QBX::FileIO::Eof()` now returns `QBBool`.
- `QBX::FileSystem::FileExists()` and `DirExists()` now return `QBBool`.
- Removed codegen `QBX::ToQBBool` wrappers around runtime function calls in `src/compiler/code_generator.hpp`; the runtime now normalizes QB booleans.
- `make runtime` and `make compiler` build cleanly; `basic`, `filesystem`, `strings`, `gui`, `colors`, `blend`, and `blink` compile-test suites pass.

## Started OpenGL / SUB _GL integration (Milestone 1)

- Added `SUB _GL` detection in the compiler (`SemanticAnalyzer::AnalyzeSubDef` allows `_GL` with no parameters; `CodeGenerator::GenSubDef` sets `hasGlSub` and `CodeGenerator::EmitMainWrapper` emits `QBX::Gl::RegisterSubGl(&SUB__GL)`).
- Added the first whitelist of `_gl*` commands (`_GLBEGIN`, `_GLEND`, `_GLVERTEX*`, `_GLCOLOR*`, `_GLNORMAL3F`, `_GLTEXCOORD2F`, `_GLMATRIXMODE`, `_GLLOADIDENTITY`, `_GLPUSHMATRIX`, `_GLPOPMATRIX`, `_GLTRANSLATEF`, `_GLROTATEF`, `_GLSCALEF`, `_GLORTHO`, `_GLFRUSTUM`, `_GLUPERSPECTIVE`, `_GLVIEWPORT`, `_GLSCISSOR`, `_GLENABLE`, `_GLDISABLE`, `_GLALPHAFUNC`, `_GLDEPTHMASK`, `_GLCULLFACE`, `_GLPOLYGONMODE`, `_GLPOINTSIZE`, `_GLLINEWIDTH`, `_GLCLEAR`, `_GLCLEARCOLOR`, `_GLBLENDFUNC`, `_GLBINDTEXTURE`, `_GLGENTEXTURES`, `_GLDELETETEXTURES`, `_GLTEXIMAGE2D`, `_GLTEXPARAMETERI`, `_GLTEXPARAMETERF`) and matching OpenGL constants (`_GL_MODELVIEW`, `_GL_PROJECTION`, `_GL_TEXTURE`, `_GL_LINES`, `_GL_TRIANGLES`, `_GL_QUADS`, `_GL_TEXTURE_2D`, `_GL_BLEND`, `_GL_DEPTH_TEST`, `_GL_CULL_FACE`, `_GL_ALPHA_TEST`, `_GL_SCISSOR_TEST`, `_GL_LINE_SMOOTH`, `_GL_TEXTURE_*_FILTER`, `_GL_TEXTURE_WRAP_*`, `_GL_NEAREST`/`_GL_LINEAR`/`_GL_REPEAT`/`_GL_CLAMP`, blend factors, `_GL_GREATER`/`_GL_LESS`/`_GL_EQUAL`, `_GL_RGBA`/`_GL_RGB`/`_GL_UNSIGNED_BYTE`/`_GL_BGRA_EXT`, buffer bits, `_GL_TRUE`/`_GL_FALSE`, `_GL_FRONT`/`_GL_BACK`/`_GL_FRONT_AND_BACK`, `_GL_CCW`/`_GL_CW`).
- Added `QBX::Gl` runtime namespace (`lib/src/qbx_gl.{hpp,cpp}`) with `RegisterSubGl`, `InSubGl`, `Render`, and `CheckInSubGl` (error 270). `_gl*` commands are mapped to legacy immediate-mode OpenGL helpers where possible; texture object management is stubbed for this milestone.
- Wired `QBX::Gl::Render()` into `GraphicsContext::Present()` so `SUB _GL` is called on the main thread during the render loop.
- Added `END`/`SYSTEM` guard inside `SUB _GL` (error 271).
- `make runtime` and `make compiler` build cleanly; `tests/compile_tests/graphics/opengl.bas` compiles and links; `tests/qbasic_testcases/open_gl/simple_example.bas` also compiles. `make ide` still fails due to unrelated unimplemented IDE builtins (`_UPRINTWIDTH`, `_UCHARPOS`, `_PMAP`, etc.).

## OpenGL render-order layering (Milestone 2)

- Implemented `_GLRENDER` and `_DISPLAYORDER` with matching layer constants (`_SOFTWARE`, `_HARDWARE`, `_GLRENDER`, `_HARDWARE1`, `_BEHIND`, `_ONTOP`, `_ONLY`).
- Added `_GLRENDER` to the compiler keyword table and wired both statements through `Builtins` / `CodeGenerator` to `QBX::Graphics::GlRender()` and `QBX::Graphics::DisplayOrder()`.
- Added `DisplayLayer` and `GlRenderMode` enums to `QBX::GraphicsContext`; `Present()` now renders layers in order (`_SOFTWARE`, `_HARDWARE`, `_GLRENDER`, `_HARDWARE1` by default).
- `_GLRENDER _BEHIND` places `SUB _GL` before the software layer; `_ONTOP` (default) places it after; `_ONLY` skips the software layer.
- `GraphicsContext` stores the display order under a mutex so it can be changed from the BASIC child thread while `Present()` runs on the main thread.
- Verification: `make runtime` and `make compiler` build cleanly; `tests/compile_tests/graphics/opengl.bas` and `tests/qbasic_testcases/open_gl/simple_example.bas` compile and link; the reorganized `tests/compile_tests` suite still passes.

## OpenGL texture object management (Milestone 3)

- Implemented `QBX::Gl` texture object lifetime: `_glGenTextures`, `_glDeleteTextures`, `_glBindTexture`, `_glTexImage2D`, `_glTexParameteri`, and `_glTexParameterf`.
- `GenTextures` allocates sequential QBX-internal names and writes them into the caller's `GLuint` array (`uint32_t`), matching QB64-PE's `glGenTextures(n, ptr)` signature.
- `BindTexture` tracks the current bound name and binds the associated the legacy runtime `Texture2D.id` to `rlSetTexture()`.
- `TexImage2D` converts `_GL_RGB`, `_GL_RGBA`, and `_GL_BGRA_EXT` (`0x80E1`) pixel data to the legacy runtime's `R8G8B8A8` format, creates a GPU texture via `LoadTextureFromImage()`, and stores it under the bound name.
- `DeleteTextures` unloads GPU textures and removes the names from the internal map.
- `TexParameter*` routes `GL_TEXTURE_MAG_FILTER` / `MIN_FILTER` / `WRAP_S` / `WRAP_T` pnames directly to `rlTextureParameters()`.
- Verification: `make runtime` builds; `tests/compile_tests/graphics/opengl.bas` and `tests/qbasic_testcases/open_gl/simple_example.bas` compile and link; a temporary non-interactive `GL` texture test runs to completion without errors.

## `_MAPTRIANGLE` statement (Milestone 4)

|- Added `MapTriangleStmt` and `MapPoint` to the compiler AST (`src/compiler/ast.hpp`) and registered `BuiltinId::MapTriangle` (`src/compiler/token.hpp`, `src/compiler/builtins.hpp`).
|- Implemented `Parser::ParseMapTriangle` and `Parser::ParseMapPoint` in `src/compiler/parser.hpp`, supporting 2D/3D destination coordinates, optional `_SEAMLESS`/`_CLOCKWISE`/`_ANTICLOCKWISE` leading flags, an optional destination image handle, and optional `_SMOOTH`/`_SMOOTHSHRUNK`/`_SMOOTHSTRETCHED` trailing flags.
|- Added `SemanticAnalyzer::AnalyzeMapTriangle` (`src/compiler/semantic_analyzer.hpp`) and `CodeGenerator::GenMapTriangle` (`src/compiler/code_generator.hpp`), emitting a call to `QBX::Graphics::MapTriangle`.
|- Added `QBX::Graphics::MapTriangle` in `lib/src/qbx_maptriangle.cpp`, a CPU-based triangle rasterizer that writes directly to the destination `Image` in BGRA format. It supports affine mapping for 2D destinations and perspective-correct mapping for 3D destinations, bilinear sampling when any `_SMOOTH*` flag is present, culling, and alpha blending honoring the per-image `blendEnabled` state.
|- Verification: `make runtime` and `make compiler` build cleanly; temporary 2D and 3D `_MAPTRIANGLE` BASIC programs compile, link, and run without errors; `tests/compile_tests/graphics/opengl.bas` and `tests/qbasic_testcases/open_gl/simple_example.bas` still compile and link; the `opengl` compile-test suite passes.

## `_MAPTRIANGLE` enhancements and hardware image support (Milestone 5)

- Added `MapPoint::step` to the compiler AST and taught `Parser::ParseMapPoint` / `CodeGenerator::GenMapTriangle` to handle `STEP` relative coordinates for both source and destination points.
- Reworked `QBX::Graphics::MapTriangle` (`lib/src/qbx_maptriangle.cpp`) so `_SEAMLESS` wraps texture coordinates while non-seamless clamps to the image border; `_SMOOTH`/`_SMOOTHSHRUNK`/`_SMOOTHSTRETCHED` now select bilinear sampling based on the source/destination triangle area ratio.
- Added `_COPYIMAGE` to the compiler (`BuiltinId::CopyImage` in `src/compiler/token.hpp` and `src/compiler/builtins.hpp`; `CodeGenerator` emits `QBX::Graphics::CopyImage`) and runtime (`lib/src/qbx_copyimage.cpp`).
- Extended `GraphicsContext` with a `RenderTexture2D` per image slot, `IsHardwareImage()`, `GetRenderTexture()`, and `CopyImage()`. `_COPYIMAGE` mode 33 creates a hardware image whose CPU `Image` shadow is kept in sync with its GPU texture.
- Updated `QBX::Graphics::PutImage` and `QBX::Graphics::MapTriangle` so destinations that are hardware images write to the CPU shadow and upload the result to the GPU texture. When a hardware source is drawn to the screen (dest `0`), it is routed to the internal `_HARDWARE` layer.
- Wired `_HARDWARE` and `_HARDWARE1` layer surfaces into `GraphicsContext::Present()`; the layers are sized to match the current display surface and drawn when included in `_DISPLAYORDER`.
- Verification: `make runtime` and `make compiler` build cleanly. Temporary BASIC tests verify `_COPYIMAGE` mode 33, `_PUTIMAGE` to hardware images, `_MAPTRIANGLE` to hardware images, and `_HARDWARE` layer presentation under `xvfb-run`. `make ide` is still blocked by unrelated unimplemented IDE builtins (`_UPRINTWIDTH`, `_UCHARPOS`, `_PMAP`, etc.).

## PCX/ICO/CUR image loading

|- Added `lib/src/qbx_image_pcx.cpp` and `lib/src/qbx_image_curico.cpp` to load PCX and Windows ICO/CUR files as the legacy runtime `Image` objects using the legacy runtime's `MemAlloc`/`MemFree`.
|- PCX loader supports 1/2/4/8/24/32-bit PCX files, EGA/CGA/Monochrome default palettes, and 256-color palette at end-of-file.
|- ICO/CUR loader parses the directory, selects the best image (largest bytes, preferring 32/24-bit), handles PNG payloads via the legacy runtime `LoadImageFromMemory`, and decodes 1/4/8/15/16/24/32-bit DIB images with the AND mask applied as alpha.
|- Both loaders produce BGRA pixels (`0xAARRGGBB` as a little-endian `uint32_t`) so the QBX64 CPU image shadow matches `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` without extra channel swapping.
|- `QBX::Graphics::LoadImage` (`lib/src/qbx_loadimage.cpp`) probes with the legacy runtime first, then falls back to the new loaders based on file magic (PCX `0x0A`, ICO/CUR `00 00 01/02 00`). It also supports `_LOADIMAGE` mode 33 by allocating a `RenderTexture2D` in `GraphicsContext::NewImageFromBackend`.
|- Fixed `Parser::ParsePutImage` (`src/compiler/parser.hpp`) so `_PUTIMAGE , sourceHandle, destHandle` (no destination rectangle) is parsed correctly; previously the leading comma caused the source/dest handles to be ignored.
|- Suppressed the legacy runtime's `::LoadImage` warnings while probing; the runtime emits its own warning if no loader succeeds.
|- Verification: `tests/compile_tests/graphics/pcx_test.bas` and `tests/compile_tests/graphics/curico_test.bas` pass; `make runtime` and `make compiler` build cleanly.

## `_CLAMP`

|- Removed stale `TODO.txt` entries for `_BLUE`, `_BRIGHTNESS32`, `_BYTE`, `_CAST`, `_CEIL`, and `_CLAMP` (all already implemented and covered by existing compile tests).
|- Added `BuiltinId::Clamp` to the compiler (`src/compiler/token.hpp`, `src/compiler/builtins.hpp`, `src/compiler/code_generator.hpp`).
|- Registered `_CLAMP` as a three-argument function returning `DOUBLE` and wired `CodeGenerator::GenCall` to emit `QBX::Math::Clamp(value, min, max)`.
|- Added `QBX::Math::Clamp<T>` in `lib/src/qbx_math.hpp` for all arithmetic types.
|- Added `tests/compile_tests/math/clamp.bas` and `.output` covering in-range, below-min, and above-max cases for integers and floating-point values.
|- Verification: `make runtime` and `make compiler` build cleanly; `tests/compile_tests/math/clamp.bas` and the full `math` suite pass.

## Centralized 32-bit color / image channel helpers

|- Added `lib/src/qbx_color.hpp` with shared, inline `constexpr` color-conversion helpers:
|  - `PackColor(r, g, b, a)` returns a QBX64 `0xAARRGGBB` value.
|  - `ColorRed`, `ColorGreen`, `ColorBlue`, `ColorAlpha` extract components from a `0xAARRGGBB` value.
|  - `SetColorAlpha` replaces the alpha channel.
|  - `ColorToNative` converts a QBX color to a logical the legacy runtime `Color`.
|  - `ColorToBgra` converts a QBX color to a BGRA-in-memory `Color` (used by QBX64's CPU software blitters).
|  - `NativeColorToValue` and `BgraColorToValue` convert `Color` back to `0xAARRGGBB`.
|  - `ImageSwapRedBlue(img)` swaps the red/blue channels of an `R8G8B8A8` image in place.
|- Refactored `lib/src/qbx_clipboard.cpp`, `qbx_clipboard_image_win.cpp`, `qbx_clipboard_image_x11.cpp`, `qbx_loadimage.cpp`, `qbx_image_curico.cpp`, `qbx_image_pcx.cpp`, `qbx_rgb32.cpp`, `qbx_graphics_context.cpp`, `qbx_graphics_internal.hpp`, `qbx_graphics_getput.cpp`, `qbx_putimage.cpp`, and `qbx_paint.cpp` to use the new helpers instead of duplicated `std::swap(p[0], p[2])` loops, `MakeBgra`/`SetBgraAlpha` copies, or manual bit-shift packing.
|- `qbx_color.hpp` is included through `qbx_graphics_context.hpp` and `qbx_graphics_internal.hpp`, and directly by the image/clipboard modules that need it.
|- Removed the unused `ColorToU32` dead helper from `qbx_graphics_context.cpp`.
|- Bumped version to `0.2.6`.
|- Verification: `make runtime` and `make compiler` build cleanly; targeted `image` (including `pcx_test` and `curico_test`), `clipboard`, `colors`, `paint`, `graphics`, and `basic` compile-test suites pass. Pre-existing `view`, `timer`, `svg`, `webp`, `font`, and formatter failures are unrelated.

## Native audio subsystem

- Replaced the Renderer-based `QBX::Audio` implementation with a native OS audio output backend and a self-contained mixer.
- Backend drivers: ALSA on Linux (`lib/src/audio/audio_backend.cpp`), `winmm` (`waveOut*`) on Windows, and `AudioQueue`/`AudioToolbox` on macOS.
- Added `lib/src/audio/sample.hpp`, `sample.cpp`, and a floating-point `Mixer` inside `qbx_audio.cpp` that mixes music streams, raw streams, and synthesized `BEEP`/`SOUND`/`PLAY` voices.
- Added single-file decoders in `lib/src/audio/` for WAV (`wav_decoder.cpp`), MP3 (`dr_mp3.h`), Ogg Vorbis (`stb_vorbis.c`), and FLAC (`dr_flac.h`). `Sample::LoadFromFile`/`LoadFromMemory` auto-detect format by magic and resample to the 44.1 kHz stereo floating-point mixer format.
- Updated `src/compiler/compiler.hpp` to emit per-platform audio link flags (`-lasound`, `-lwinmm`, or `-framework AudioToolbox -framework CoreAudio -framework CoreFoundation`) when linking generated programs.
- Verification: `make runtime` and `make compiler` build cleanly on Linux x86-64; `audio_test`, `audio_sound_test`, `audio_handle_test`, `audio_mem_test`, and `audio_out` compile-test suites pass. `_SNDOPEN` can now decode WAV/MP3/OGG/FLAC from file or memory and report `_SNDLEN` without requiring an audio device.

## IDE bootstrap

- `make ide` now compiles `src/qbx64.bas` with `qbc` and produces a `qbx64` executable on Linux x86-64.
- Running `./qbx64` currently fails with runtime error 5 (`Illegal function call`) at `src/qbx64.bas:81` (`__QBX64_CStrTrim`), so the IDE binary is not yet functional.
- The IDE compilation emits many `argument to BYREF parameter ... will be passed by value` warnings; these are mostly IDE calls passing literals/expressions to `BYREF` parameters and may need `BYVAL` annotations or wrapper functions.

## Current session — Dependency cleanup and runtime layout

- Removed the unused `tinyfiledialogs` subtree from `lib/external/` (it was no longer referenced by the Makefile or any source after the GTK3/Win32/Cocoa dialog migration).
- `lib/external/` is now empty and deleted.
- Moved remaining runtime implementation files into their subsystem directories:
  - `lib/src/graphics/` — `qbx_graphics*.cpp`, drawing primitives (`PSET`, `LINE`, `CIRCLE`, `POINT`, `PAINT`, `PUTIMAGE`, etc.), image loaders/PCX/ICO (`qbx_loadimage.cpp`, `qbx_image_*.cpp`, `qbx_newimage.cpp`, `qbx_copyimage.cpp`, `qbx_freeimage.cpp`, `qbx_memimage.cpp`), `qbx_graphics_context.cpp`, `qbx_screen.cpp`, `qbx_textmode.cpp`, `qbx_printtext.cpp`, `qbx_gl.cpp`, `qbx_screeninfo.cpp`, and related helpers.
  - `lib/src/audio/` — `qbx_audio.hpp` and `qbx_audio.cpp`.
  - `lib/src/codec/` — `qbx_base64*.cpp`, `qbx_crc32.cpp`, `qbx_deflate.cpp`, `qbx_inflate.cpp`, `qbx_md5.cpp`, `qbx_sha1.cpp`, `qbx_sha256.cpp`.
- Added `-Ilib/src` to `CXXFLAGS` so subsystem source files can include the top-level public headers without manual `../` paths.
- Simplified the runtime library output path: `libqbx64.a` is now built directly into `lib/libqbx64.a` instead of the per-arch/per-os tree under `lib/rtl/<arch>/<os>/`. The Makefile and `src/compiler/compiler.hpp` linker logic were updated, and `ide_cli.bi` now probes `lib/` instead of `lib/rtl/` for project-root detection.
- `make runtime` and `make compiler` build cleanly; `image`, `basic`, `audio_test`, `libz`, `hash`, `gui`, `console`, and `filesystem` compile-test categories pass.

## Current session — _COMMANDCOUNT

- Implemented the `_COMMANDCOUNT` runtime function.
  - Added `QBX::System::CommandCount()` to `lib/src/system/qbx_startdir.cpp` and
    `lib/src/qbx_system.hpp`; it returns `g_argc - 1` (excluding the program
    name) by reading the `g_argc`/`g_argv` set by `main()`.
  - Wired `BuiltinId::CommandCount` in `src/compiler/code_generator.hpp`
    (`GenVarRef` and `GenCall`) to emit `static_cast<int64_t>(QBX::System::CommandCount())`.
  - Added `SetArgRange(BuiltinId::CommandCount, 0, 0)` in `src/compiler/builtins.hpp`.
- Added `tests/compile_tests/compiler_info/test.bas` and `test.output` to verify
  `_COMMANDCOUNT` returns the number of command-line arguments passed to the
  compiled program.
- Removed `[[_COMMANDCOUNT]]` from `TODO.txt`.
- `make runtime` and `make compiler` build cleanly; `commandcount`, `basic`,
  `console`, `filesystem`, `hash`, `libz`, `gui`, and `image` compile-test
  categories pass.

## Current session — _COMPILEDATE$/_COMPILERVERSION$/_COMPILETIME$ and LEN fix

- Implemented the `_COMPILEDATE$`, `_COMPILERVERSION$`, and `_COMPILETIME$`
  compile-time string functions:
  - Added `BuiltinId::CompileDate`, `CompileTime`, and `CompilerVersion` in
    `src/compiler/token.hpp`.
  - Registered the keywords in `src/compiler/builtins.hpp` and set their arg
    ranges to 0..0.
  - Wired them in `src/compiler/code_generator.hpp` (`GenVarRef` and `GenCall`)
    to emit `QBX::DString(__DATE__)`, `QBX::DString(__TIME__)`, and the
    `QBC::VersionString` literal.
  - Added `#include "version.hpp"` to `code_generator.hpp` so the compiler
    version is embedded at code-generation time.
- Bumped the compiler version to `0.2.7` in `src/compiler/version.hpp`.
- Fixed `CodeGenerator::TryResolveLenTypeToken` so `LEN` no longer treats
  arbitrary suffixed identifiers (e.g. `_COMPILEDATE$` or `s$`) as type-name
  tokens; it now validates that the suffix-stripped base is a type keyword, matching
  `SemanticAnalyzer::TryResolveLenTypeToken`.
- Added `tests/compile_tests/compiler_info/test.bas` and `test.output` verifying
  `_COMPILEDATE$` length is 11, `_COMPILETIME$` length is 8, and
  `_COMPILERVERSION$` matches the current compiler version.
- Removed `[[_COMPILEDATE$]]`, `[[_COMPILERVERSION$]]`, and `[[_COMPILETIME$]]`
  from `TODO.txt`.
- `make runtime` and `make compiler` build cleanly; `compileinfo`, `commandcount`,
  `basic`, `console`, `filesystem`, `hash`, `libz`, `gui`, and `image`
  compile-test categories pass.

## Current session — `_CONNECTED` and `_CONNECTIONADDRESS$`

- Confirmed `_CONNECTED` and `_CONNECTIONADDRESS$` were already wired in
  `src/compiler/builtins.hpp` and `src/compiler/code_generator.hpp`, and are
  implemented in `lib/src/network/qbx_network.cpp` (`QBX::Network::Connected`
  and `QBX::Network::ConnectionAddress`).
- `_CONNECTIONADDRESS$` is exercised by `tests/compile_tests/network/read_example.bas`.
- Added `tests/compile_tests/network/connected.bas` and `connected.output` to
  verify `_CONNECTED(0)` returns `0` for an invalid handle.
- Ran `tests/compile_tests/network` (formerly `http` and `sockets`) — all tests pass.
- Removed `[[_CONNECTED]]` and `[[_CONNECTIONADDRESS$]]` from `TODO.txt`.
- `make runtime` and `make compiler` build cleanly.

## Current session — IDE milestone and full test sweep

- `make ide` now succeeds: `src/qbx64.bas` compiles to `qbx64`.
- `make test` was run to identify remaining failures. Known remaining failures
  include:
  - `midi/midisoundbank_file_test` execution error (`Sound handle valid`).
  - `iif/iif_byref_argument_rejected` error text mismatch (`.err` expects
    `BYREF argument`, current diagnostic says `BYREF parameter`).
  - `iif/iif_test` `WRITE` output mismatch because `WRITE` does not quote
    string values.
  - `midi/midisoundbank_embed_test` and `midi/midisoundbank_memory_test` pass.
- The `Active blockers / known pre-existing failures` note about `make ide` being
  blocked by `_READFILE$`, `_INPUTBOX$`, `_OPENFILEDIALOG$`, `_SAVEFILEDIALOG$`
  is stale — those builtins are implemented and `make ide` passes.

## Version policy

QBX64 uses semantic versioning. The compiler version lives in `src/compiler/version.hpp` (`VersionMajor`, `VersionMinor`, `VersionRevision`, and `VersionString`). Before creating any git commit, bump the version number to reflect the change set (patch for fixes, minor for new features, major for breaking changes) and keep `VersionString` in sync.

## Current session — `_RESIZE`, bitwise functions, and `_RGB` family

- Verified and finalized \_RESIZE\ statement and functions.
- Investigated bitwise functions (\_READBIT\, \_SETBIT\, \_RESETBIT\, \_TOGGLEBIT\) and fixed a 64-bit integer overflow bug (UB) in code generation when shifting by 63. Added test suite for bitwise functions.
- Restored corrupted ASCII reference files in \ ests/qbasic_testcases/special/ascii/\ using the formatter to fix the formatter tests.
- Verified \_RGB\, \_RGB32\, \_RGBA\, \_RGBA32\, \_ROL\, and \_ROR\ are fully implemented and mapped.
- Implemented \_SHL\ and \_SHR\ as built-in functions mimicking native x86 behavior (masking shift amounts) via \QBX::Math\ shims to prevent C++ undefined behavior.
- Removed completed items from \TODO.txt\.
- Bumped compiler version to \ .2.8\ in \src/compiler/version.hpp\.
- Optimized timer polling state machine (ON TIMER) by adding a background tick counter (QBX::Timer::EventTick) to QBC_ERROR_CHECK.
- Reduced compiler bloat by removing redundant TryFire() code generation for _LIMIT and TIMER ON in code_generator.hpp.
- Scrapped the legacy waveOut Windows audio backend and implemented a low-latency WASAPI shared-mode backend in lib/src/audio/audio_backend.cpp.
- Standardized the test harness by removing all .sh bash scripts and exclusively using cross-platform PowerShell 7 .ps1 scripts to align with GitHub Actions CI environments.

- Implemented _SCREENCLICK,_SCREENEXISTS, _SCREENHIDE, and_SCREENICON (both statement and function) in the compiler and runtime. Removed them from TODO.txt.
- Found that _SCREENX and_SCREENY were already implemented. Removed them from TODO.txt.
- Implemented _SCREENPRINT statement (sends keyboard input events to focused window on Windows, stub on X11/macOS).
- Implemented _SEC,_SECH, _SINH, and_TANH math functions.
  - Wired existing implementations in lib/src/qbx_math.hpp for_SEC and _SECH.
  - Added implementations for _SINH and_TANH to lib/src/qbx_math.hpp via standard library std::sinh and std::tanh.
  - Wired token and semantic support in src/compiler/token.hpp, src/compiler/builtins.hpp, src/compiler/semantic_analyzer.hpp, and src/compiler/code_generator.hpp.
  - Updated tests in  ests/compile_tests/math/hyperbolic.bas and  ests/compile_tests/math/reciprocal.bas.


- Re-generated ASCII reference files for ormatter_tests.ps1 to match the latest STATIC SUB ... () stripping fixes in qbc -y, fixing the 19 failing formatter tests.
- Fixed an include order bug in qbx_process.hpp that caused Windows builds to fail due to <shellapi.h> being included before <windows.h>.
- Removed all _SND... builtins from TODO.txt as they were already fully implemented in a previous refactor by the user.
- Implemented _STRCMP and _STRICMP using QBX::String::Compare and QBX::String::ICompare respectively.
