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

## Known Issues & Next Steps

- **macOS environ linkage issues**: Several tests in the `system/` category (e.g. `environ_test.bas`, `set_environ.bas`, `environcount.bas`) currently fail to link on macOS (`symbol(s) not found for architecture arm64: ___environ`). The POSIX fallback in `lib/src/system/qbx_environ.cpp` using `extern "C" char **__environ;` is incorrect for Apple platforms (should use `_NSGetEnviron()` from `<crt_externs.h>`).
- **Continuous Integration**: Set up CI pipelines to validate platform runners across Linux, macOS, and Windows.

## Active Blockers

- None currently.
