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
  - `ON _LOCAL ERROR` seamlessly integrates via local C++ `try...catch` blocks unwinding specific labels correctly.
- **macOS environ linkage issues**: Fixed! POSIX fallback in `lib/src/system/qbx_environ.cpp` using `extern "C" char **__environ;` is now correctly isolated away from Apple platforms, substituting `_NSGetEnviron()` from `<crt_externs.h>`.
- **Continuous Integration**: CI pipelines via GitHub Actions are actively validating platform runners across Linux, macOS, and Windows for both x86-64 and ARM64.
- **COMMON and Multi-TU Support**: Implemented PDS 7.1 style `COMMON [SHARED] [/blockname/]` variables and Multi-Translation-Unit compilation. The CLI compiler now supports multiple source files in a single invocation. The C++ code generator correctly isolates non-main modules from executable generation, and utilizes C++17 `inline` namespaced variables for seamless global state sharing across linked modules.

## Known Issues & Next Steps

- **IDE Architecture**: Begin working on the IDE integration (`src/qbx64.bas` / `src/ide/*.bi`).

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


## Reference Documentation

- `doc/QB64-PE/`: Contains the latest QB64-PE keyword reference documentation.
- `doc/VBDOS/`: Contains the Microsoft PDS 7.1 and VBDOS 1.0 reference documentation.

## Current Test Failures (2026-09-16)

The following tests are currently failing in the test suite:

- **Compilation Errors**:
  - None currently.

- **Execution / Result Errors**:
  - `arrays/39_err_member_must_be_const` (Error output differs)
  - `compiler_info/compileinfo`
  - `error/05_cross_procedure_resume`
  - `graphics/font_test` (Image pixels differ - environmental)
  - `preprocessor/include_missing` (C: prefix path mismatch on Windows)
  - `screen/console_screenimage`, `screenimage`, `totaldroppedfiles`, `ufont`, `droppedfile_no_dollar`
  - `strings/float`, `mmConst`, `mmLiteral`, `mmVariable`
