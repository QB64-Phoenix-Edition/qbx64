# QBX64 Runtime — Agent Instructions

This file applies to the `src/runtime/` subsystem. It provides specific instructions for working on the self-contained C++20 runtime library (`lib/libqbx64.a`).

---

## Architectural Principles

1. **Self-Contained (Zero Third-Party Dependencies)**:
   - No external multimedia frameworks (no SDL, no raylib, no GLFW).
   - Use OpenGL hardware acceleration + software rasterizer fallback.
   - Native platform windowing: Win32 (Windows), Cocoa (macOS), X11 (Linux).
   - Native audio backends: WASAPI (Windows), ALSA (Linux), AudioQueue (macOS).

2. **Dependency Hierarchy** (use earliest applicable):
   1. C++20 standard library (`<algorithm>`, `<filesystem>`, `<chrono>`, `<thread>`, `<mutex>`, `<charconv>`).
   2. C standard library (`<cstdio>`, `<cstdlib>`, `<cstring>`, `<cmath>`, `<ctime>`).
   3. Common POSIX APIs available via LLVM-MinGW Clang (`stat`, `localtime_r`, `setenv`, `dlfcn.h`).
   4. Clang compiler intrinsics (`__builtin_clz`, `__builtin_ctz`, `__builtin_popcount`, `__builtin_bswap`).
   5. OS-specific APIs as last resort (Win32, termios, X11, Cocoa).

3. **No Assembly Language & No Arbitrary Limits**:
   - Runtime code must be portable C++20 across x86-64 and ARM64.
   - Do not introduce arbitrary limits, fixed-size buffers, maximum handle/record counts, or synthetic caps unless strictly dictated by the OS, external API, or language specification; verify runtime behavior across Windows, Linux, and macOS (and against `../QB64pe/` when documentation is ambiguous).

---

## Threading & Graphics Model

- **Child Thread**: The compiled BASIC user code runs on a secondary thread (`qbx_main`).
- **Main Thread**: The main process thread owns the native window, event loop, and OpenGL context.
- **Main-Thread Dispatch**: Any OpenGL, window, or display mutation initiated by BASIC builtins must be dispatched to the main thread via:
  ```cpp
  MainLoop::RunOnMainThread([&]() {
      // OpenGL / window calls here
  });
  ```
- **Mouse cursors**: Track the selected cursor independently of visibility and pointer lock. Reapply it on bare `_MOUSESHOW` and window cursor events. Release owned cursors on replacement and window teardown.

---

## Output, Lifecycle & Exit Semantics

- **`_ECHO`**: Writes directly to `stdout` in all graphics and console modes. Test cases must use `_ECHO`.
- **`SYSTEM [code]`**: Immediately terminates the process without prompting. Automated tests must terminate with `SYSTEM`.
- **`END [code]`**: Displays `"Press any key to continue"` and waits for interactive keypress before process exit.

---

## Platform Portability Guidelines

- **Windows**:
  - Always define `NOMINMAX` before including `<windows.h>` to avoid macro collisions with `std::min`/`std::max`.
  - Pass `-D_CRT_SECURE_NO_WARNINGS` to avoid MSVC security deprecation warnings on CRT routines.
  - Windows UCRT does not declare POSIX `ssize_t` (`recv` returns `int`).
- **macOS**:
  - Use `<crt_externs.h>` with `_NSGetEnviron()` instead of `extern "C" char **__environ;`.
  - GLU deprecated API warnings are silenced on Clang.
- **MinGW**:
  - Use `__mingw_snprintf` in string conversions to preserve 80-bit x87 `long double` precision for `_FLOAT`.

---

## Subprocess Execution & Errors

- **Process Spawning**: Restricted to `QBX::Process`. Do not call `system()`, `popen()`, `fork()`/`exec*()`, or `CreateProcess` directly.
- **Runtime Errors**: Raise errors via `QBX::Error::Raise(Error::Code::..., line, file)`.
- **Memory descriptors**: Keep `_MEM` descriptors trivially copyable. Use the shared lifetime ID for raw views and allocations, and hold `Memory::AcquireAccess` through checked reads or writes.
- **Statement checks** preserve the error check before event polling and keep the resume jump in the generated function. Put the longer dispatch paths in helpers so `QBC_ERROR_CHECK` stays compact.
