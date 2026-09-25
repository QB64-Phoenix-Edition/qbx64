# QBX64 Memory

Short-term context and actionable items for the QBX64 project.

## Current State & Milestones Achieved

- **Toolchain Standardization**: The project strictly requires Clang/LLVM across all platforms (LLVM-MinGW for Windows, Apple Clang for macOS, standard Clang for Linux). This ensures uniform compilation and paves the way for future LLDB integration to power the IDE debugger.
- **Compiler & Runtime Pipeline**: Fully migrated to a header-only C++20 pipeline (`src/compiler/*.hpp`) and a self-contained runtime (`lib/src/*.cpp`).
- **Legacy Backlog Completed**: All outstanding functions, statements, and missing legacy runtime behaviors from the original `TODO.txt` backlog have been implemented.
- **Cross-Platform Readiness**: The build tools and runtimes are stabilized across Linux, macOS, and Windows.
- **Test Harness**: Standardized on PowerShell 7 scripts. The formatter test suite was removed pending IDE integration.
- **Unstructured Control Flow (Error/Timer Handlers)**: Completely re-architected cross-procedure `ON ERROR GOTO` and `ON TIMER(n) GOSUB` handling via AST cloning (the "thunk" architecture).
  - Global dispatch thunks (`QBC_GlobalErrorDispatch` and `__qbc_timer_handler_...`) now duplicate the entire main-module AST.
  - This solves crashes with `RESUME <label>`, `RESUME NEXT`, and allows `GOSUB` inside legacy game handlers (like `aklabeth.bas`) without corrupting the C++ stack.
  - `ON LOCAL ERROR` seamlessly integrates via local C++ `try...catch` blocks unwinding specific labels correctly.
- **macOS environ linkage issues**: Fixed! POSIX fallback in `lib/src/system/qbx_environ.cpp` using `extern "C" char **__environ;` is now correctly isolated away from Apple platforms, substituting `_NSGetEnviron()` from `<crt_externs.h>`.
- **Continuous Integration**: CI pipelines via GitHub Actions are actively validating platform runners across Linux, macOS, and Windows for both x86-64 and ARM64.
- **COMMON and Multi-TU Support**: Implemented PDS 7.1 style `COMMON [SHARED] [/blockname/]` variables and Multi-Translation-Unit compilation. The CLI compiler now supports multiple source files in a single invocation. The C++ code generator correctly isolates non-main modules from executable generation, and utilizes C++17 `inline` namespaced variables for seamless global state sharing across linked modules.
- **Prefix and Postfix `_DYNAMIC` / `_STATIC` Qualifiers**: Implemented full support for both prefix and postfix `_DYNAMIC` and `_STATIC` array qualifiers matching QB64-PE behavior across `TYPE ... END TYPE`, `DIM [SHARED]`, `STATIC`, and `COMMON` declarations, including statement-level modifiers (`DIM SHARED _DYNAMIC`, `DIM _DYNAMIC SHARED`) and per-declarator overrides (`DIM _DYNAMIC a(10), _STATIC b(10)`).
- **`_ENUM .. END _ENUM` Language Extension**: Implemented modern enumerated types with exclusively qualified member access (`EnumName.Member`), unique translation-unit names, optional underlying integer storage (`AS <type>`, defaulting to `LONG`), auto-incrementing numbering, compile-time constant member expressions, full implicit integer compatibility (in expressions, array bounds, variables, parameters, and `SELECT CASE`), and strict `END _ENUM` block termination. Documented in `doc/extensions/enum.md`.
- **`AS ANY` First-Class Support**: Implemented `TypeRef::Kind::Any` throughout the compiler pipeline. `AS ANY` in `DECLARE SUB/FUNCTION` is now a UDT-scoped forward-declaration mechanism — the parameter type is refined to the concrete UDT at the first call site that passes a UDT argument. Primitives and strings produce a compile-time error. Post-analysis `ValidateProcedureDeclarations` catches unrefined ANY at end-of-TU. External (`DECLARE LIBRARY`) procedures remain unrestricted. The four legacy test cases (gor64, nib64, 3dsviewer, jpegmake) that use this pattern all compile correctly. 9 new compile tests added.
- **Legacy `ABSOLUTE` and `INTERRUPT`/`INTERRUPTX` Implementation**:
  - `ABSOLUTE` is retained as a built-in statement supporting the extended syntax `[CALL] ABSOLUTE([argumentlist,] integervariable)`. In QBX64, `ABSOLUTE` evaluates arguments for side-effects and throws runtime error 80 (`FeatureRemoved`), which can be trapped via `ON ERROR`.
  - `INTERRUPT` and `INTERRUPTX`, along with `RegType` and `RegTypeX`, are no longer keywords or built-ins. They are declared in `inc/qb.bi` and implemented in the runtime library (`lib/src/system/qbx_legacy.cpp`) with mangled names (`SUB_INTERRUPT` and `SUB_INTERRUPTX`), throwing runtime error 80 (`FeatureRemoved`).
  - Preprocessor include path resolution now defaults to searching `inc/` for header files when resolving `$INCLUDE: '...'`, allowing `$INCLUDE: 'qb.bi'` and `$INCLUDE: 'qbx.bi'` to resolve without requiring `inc/` prefixes.
- **First-Class Core Keywords `LOCAL`, `BYVAL`, and `CDECL`**:
  - `_LOCAL` has been dropped in favor of the standard QBasic/QB4.5/PDS 7.1 reserved keyword `LOCAL`.
  - `LOCAL` is now a first-class core keyword, supporting `ON LOCAL ERROR GOTO <label>`, `ON LOCAL ERROR RESUME NEXT`, and `ON LOCAL ERROR GOTO 0`.
  - `LOCAL`, `BYVAL`, and `CDECL` are strictly treated as reserved keywords and prohibited from being used as identifiers (variable names, assignments, procedure names, parameter names, type names, or enum members).
- **Legacy Memory Operations Overhaul (`DEF SEG`, `VARSEG`, `VARPTR`, `SADD`, `VARPTR$`, `PEEK`, `POKE`)**:
  - `DEF SEG [= address]` and `VARSEG(var)` now evaluate arguments for side-effects and raise runtime error 80 (`FeatureRemoved`), reflecting the lack of 16-bit segmented memory in 64-bit flat addressing.
  - `VARPTR(var)` and `SADD(str$)` are now first-class 64-bit address functions returning `_OFFSET` (`intptr_t`), aligning them with `_OFFSET(var)` and preventing pointer truncation on 64-bit OSes.
  - `PEEK(addr)` and `POKE addr, val` operate on flat 64-bit memory addresses, protected by a safety guard: addresses `< 0x10000` (64 KB, including legacy DOS BIOS/hardware addresses like `&H417` or `&HA000`) raise runtime error 80 (`FeatureRemoved`) rather than causing fatal hardware access violations/segfaults.
  - `VARPTR$(var)` returns a self-delimiting string token with an unprintable sentinel marker (`"\x01VAR:<type>:<hex_address>;"`), and `DRAW` and `PLAY` unpack this token for command substrings (`X`) and dynamic numeric parameters (`=`).
- **Legacy Hardware Port Operations Deprecation (`INP`, `OUT`, `WAIT`)**:
  - `OUT port, data`: Evaluates both arguments for side-effects, checks numeric types at compile time, and raises runtime error 80 (`FeatureRemoved`).
  - `INP(port)`: Evaluates argument for side-effects, checks numeric type at compile time, raises runtime error 80 (`FeatureRemoved`), and returns 0.
  - `WAIT port, andMask [, xorMask]`: Evaluates all arguments for side-effects, checks numeric types at compile time, and raises runtime error 80 (`FeatureRemoved`).
  - Documented in `doc/extensions/legacy-dos.md` along with modern equivalents (`_PALETTECOLOR`, `_DISPLAY`, `_LIMIT`, `_KEYDOWN`, `_KEYHIT`). Error tests added in `tests/compile_tests/legacy/` and `tests/compile_tests/system/`.



## QB64-PE v4.7.0 Compatibility Support

Reference: [QB64-PE Wiki - v4.7.0 Search](https://qb64phoenix.com/qb64wiki/index.php?search=v4.7.0)  
Documentation dump: `doc/QB64-PE/`

### Feature Matrix & TODO List

1. **Precision Promotions**
   - [x] `_AXIS`: Return type promoted from `SINGLE` to `DOUBLE` (compiler builtins + input state)
   - [x] `_MOUSEMOVEMENTX`: Return type promoted from `SINGLE` to `DOUBLE` (compiler builtins + input state)
   - [x] `_MOUSEMOVEMENTY`: Return type promoted from `SINGLE` to `DOUBLE` (compiler builtins + input state)
   - [x] `_MOUSEMOVE`: Parameter coordinates promoted from `INTEGER` to `DOUBLE` (`_MOUSEMOVE col#, row#`)
   - [x] `_MOUSEWHEEL`: Return type promoted from `LONG` to `DOUBLE`; optional `axis&` argument added (0 = vertical, 1 = horizontal) across Win32, X11, and macOS

2. **New Functions**
   - [x] `_UPTIME#`: Monotonic high-resolution double-precision uptime in seconds using C++20 `std::chrono::steady_clock` (cross-platform)
   - [x] `_DESKTOPREFRESHRATE&`: Monitor vertical refresh rate in Hz for current display across Win32, X11, and macOS (with non-window primary monitor fallback)
   - [x] `_MOUSEDISABLED%%`: Returns -1 if mouse locked in raw mode via `_MOUSEHIDE _DISABLE`, 0 otherwise (cross-platform tracking in `InputState`)

3. **New Statements & Extensions**
   - [x] `_MOUSEHIDE [_DISABLE]`: `_DISABLE` option locks mouse into raw motion input mode across Win32, X11 (`XGrabPointer`), and macOS (`CGAssociateMouseAndMouseCursorPosition`); `_MOUSESHOW` restores normal mode
   - [x] `_WINDOWHANDLE[(handleType&)]`: Optional `handleType&` parameter (0=window, 1=display/DC, 2=GL context, 3=GLXWindow); returns `_OFFSET` across Win32, X11, and macOS
   - [x] `_WINDOWSIZELIMIT [(minW&, minH&)] [- (maxWidth&, maxHeight&)]`: Restricts window resizing minimum and maximum pixel/character bounds across Win32 (`WM_GETMINMAXINFO`), X11 (`XSetWMNormalHints`), and macOS (`setContentMinSize:` / `setContentMaxSize:`)
   - [x] `_MOUSECURSOR imageHandle& [, (hotspotX&, hotspotY&)]`: Sets hardware mouse cursor from loaded/created image handle across Win32 (`CreateIconIndirect`), X11 (`XCreatePixmapCursor`), and macOS (`NSCursor` / `NSBitmapImageRep`); handle 0 restores default

4. **Cross-Platform Parity**
   - [x] `_CAPSLOCK (function)`: Cross-platform query across Windows (`GetKeyState`), Linux (`XkbGetIndicatorState`), and macOS (`CGEventSourceFlagsState`)
   - [x] `_NUMLOCK (function)`: Cross-platform query across Windows (`GetKeyState`), Linux (`XkbGetIndicatorState`), and macOS (`CGEventSourceFlagsState`)
   - [x] `_SCROLLLOCK (function)`: Cross-platform query across Windows (`GetKeyState`), Linux (`XkbGetIndicatorState`), and macOS
   - [x] `_SCREENMOVE`: Cross-platform support (already implemented across Windows, Linux, macOS in QBX64)
   - [x] `_WINDOWHANDLE`: Cross-platform support for native window/context handles (HWND/HDC/HGLRC on Win32, Window/Display/GLXContext/GLXWindow on X11, NSWindow/NSView/NSOpenGLContext on macOS)

- **IDE Decoupling & Simplification**:
  - `qbc` is the standalone compiler driver with multi-TU support, headless compilation, formatting (`-y`), syntax checking (`-k`), and compiler options (`-z`, `-w`, `-e`, `-f:...`).
  - `qbx64` is purely an interactive graphics-only IDE. Removed `$CONSOLE` directives, headless/batch modes (`-x`, `-c`, `-y`, `-k`, `-o`, `-w`, `-q`, `-z`, `-f:...`), and `-l:<line>`.
  - Removed `ide_logger.bi` and `ide_status.bi` in favor of QB64-PE native logging (`_LOGINFO`, `_LOGWARN`, `_LOGERROR`, `_LOGTRACE`).
  - Simplified CLI syntax to `qbx64 [options] [source1.bas] [source2.bas] ...`.
  - Help (`-?`, `-h`, `--help`), version (`-v`, `--version`), and unknown options display native GUI messageboxes (`_MESSAGEBOX`).
  - Multiple source files are parsed and path-normalized, preparing for future multi-buffer/tab support.

## Active Blockers

- None currently.

## Test Results

- [x] `SINEWAVE.BAS`, `TORUS.BAS`, `QSPACE.BAS`: Fixed stack-corruption caused by newlines leaving dummy values on the stack, which threw off `LINE` and `CIRCLE` varargs counts.
- [x] `REMLINE.BAS`: Fixed `ParseData()` incorrectly stopping at `ELSE` (which is normally a statement terminator).
- [x] `xwing.bas`, `carracingenglish.bas`, `sudoku.bas`: These now compile successfully thanks to the cascaded AST parser fixes.
- [x] `GORILLA.BAS` / `NIBBLES.BAS`: QBasic 1.1 (`magic=2300`) files. Discovered that the binary format completely strips local symbol names. Modified the decoder to auto-generate unique variable names (e.g. `LVAR_86`) for local offsets `< 0x60`, perfectly resolving the out-of-bounds junk string generation.
- [x] `QBLOCKS.BAS` / `MANDEL.BAS` / `PALETTE`: Fixed `PALETTE USING {array}` syntax by emitting the `USING` keyword, skipping `-1` color values as per standard behavior, and emitting `ResetPalette()` for bare `PALETTE` statement.
- [x] `QCARDS.BAS`: Fixed C++ codegen/type-checking failing due to `int16_t` being assigned/compared to a User-Defined Type (`TYPE_PERSON`).
- [x] `QMAZE.BAS`: Fixed `Label "TIMERUPDATE" not defined` error via the event handler thunk architecture.
- [x] `MANDEL.BAS` and `TORUS.BAS`: Fixed `SHARED` array resolution in code generation. Global arrays declared `SHARED` in subroutines are now correctly aliased and looked up across scopes, fixing `static_cast<int64_t>(0) = ...` assignments and type mismatch errors.
- [x] **Graphics Window Display Flip**: Fixed `GraphicsContext::Display` in `lib/src/graphics/qbx_graphics_context.cpp` passing `-tex.height` to the `Software` layer, which caused all windowed graphics to render upside-down and vertically mirrored. Changed to positive `tex.height` while keeping negative height for OpenGL hardware FBO render targets.
- [x] **`WINDOW` and `VIEW` Coordinates**:
  - Enhanced `CIRCLE` in `lib/src/graphics/qbx_circle.cpp` to map center coordinates via `PMap`, scale radius to horizontal window units, apply `VIEW` origin offsets, and clip pixels/scanlines to the active viewport.
  - Enhanced `PAINT` in `lib/src/graphics/qbx_paint.cpp` to map seed coordinates via `PMap`/`VIEW` and bound flood fills within the active viewport.
  - Enhanced `POINT` in `lib/src/graphics/qbx_point.cpp` to support viewport-relative coordinates and return -1 when out of bounds as per QuickBASIC/VBDOS specifications.
  - Enhanced `GET` and `PUT` in `lib/src/graphics/qbx_graphics_getput.cpp` to map logical coordinates through `PMap` and `VIEW`.
  - Added new regression test `tests/compile_tests/graphics/window_circle_paint.bas`.

- [x] **Default GUI Window & `SCREEN 0`**: Programs start in GUI mode with default `SCREEN 0` (80x25) unless `$CONSOLE:ONLY` is specified. `PRINT` routes to the graphics window by default, and to stdout under `$CONSOLE:ONLY` or `_DEST _CONSOLE`.
- [x] **`END` vs `SYSTEM` Semantics**:
  - `SYSTEM [code]`: Immediately exits process without prompting.
  - `END [code]`: In GUI mode, sets `_DEST _DISPLAY`, prints `"Press any key to continue"` at bottom of screen, auto-displays, clears key buffer, and waits for keypress. In console-only mode, displays `"Press any key to continue"` (Win32) / `"Press enter to continue"` (POSIX) and waits.
  - Falling off end of main behaves as `END`.
- [x] **`_ECHO` Language Extension & Test Migration**:
  - `_ECHO` works identically to `PRINT` but always routes to `stdout`, available in all modes (with or without `$CONSOLE`).
  - Migrated entire test suite to output via `_ECHO` and terminate main execution with `SYSTEM` to prevent CI hanging on `"Press any key to continue"`.
- [x] **MinGW `_FLOAT` Formatting**: Fixed 80-bit x87 `long double` truncation on MinGW by using `__mingw_snprintf` in `lib/src/qbx_str.cpp`, resolving precision issues in `strings/float`, `mmConst`, `mmLiteral`, `mmVariable`.
- [x] **Test Failures Resolved**: Fixed `compiler_info/compileinfo`, `error/05_cross_procedure_resume`, `screen/droppedfile_no_dollar`, `screen/screenimage`, `screen/totaldroppedfiles`, `screen/ufont`, `filesystem/bsave_bload_test`, and `procedures/declare_any_multitu_udt`.

## Reference Documentation

- `doc/QB64-PE/`: Contains the latest QB64-PE keyword reference documentation.
- `doc/MS-BASIC/`: Contains the Microsoft QuickBASIC 4.5, PDS 7.1 and VBDOS 1.0 reference documentation.
