# QBX64 Memory

Short-term context and actionable items for the QBX64 project.

## Current State & Milestones Achieved

- **Toolchain Standardization**: The project now strictly requires Clang/LLVM across all platforms (LLVM-MinGW for Windows, Apple Clang for macOS, standard Clang for Linux). This ensures uniform compilation and paves the way for future LLDB integration to power the IDE debugger.
- **Compiler & Runtime Pipeline**: Fully migrated to a header-only C++20 pipeline (`src/compiler/*.hpp`) and a self-contained runtime (`lib/src/*.cpp`).
- **Legacy Backlog Completed**: All outstanding functions, statements, and missing legacy runtime behaviors from the original `TODO.txt` backlog have been implemented and the file removed.
- **Cross-Platform Readiness**: The build tools and runtimes have been stabilized across Linux, macOS, and Windows. `mingw32-make all` correctly builds `qbc.exe` and `qbx64.exe` (IDE) with 0 warnings (recently patched out all `BYREF` literal warnings in IDE codebase).
- **Test Harness**: Standardized on PowerShell 7 scripts for running the compiler test suite and legacy QBasic test suite (`pwsh ./tests/qbasic_tests.ps1 ./qbc.exe`). The legacy QBasic tests (`ssimpire.bas`, etc.) compile perfectly with recent fixes to array extraction in AST `MemberExpr` nodes.

## Known Issues & Next Steps

- **ON ERROR / ON TIMER Refactoring**: Currently `ON TIMER` and `ON ERROR` rely on generated C++ stack checks and computed gotos that limit the architectural flexibility. We plan to refactor the lock-free timers and error handling mechanism.
- **Continuous Integration**: The user plans to set up CI pipelines to validate platform runners across Linux, macOS, and Windows. Code must remain cross-platform (no platform-specific stubs left unattended).

## Active Blockers

- None currently.
