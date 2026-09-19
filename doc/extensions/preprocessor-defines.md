# Built-in Preprocessor Defines

## Overview

The QBX64 preprocessor sets a small set of built-in defines that can be used
inside `$IF`/`$ELSEIF` conditions. These are separate from C/C++ host-compiler
macros such as `_WIN32` or `__APPLE__`; they are BASIC-level preprocessor
symbols consumed by `$IF ... THEN`.

## OS defines

The following pairs are defined only for the host OS on which the compiler is
running:

| Pair / alias | Host condition |
| -------------- | ---------------- |
| `WIN` / `WINDOWS` | Windows |
| `MAC` / `MACOSX` / `MACOS` | macOS |
| `LNX` / `LINUX` | Linux |

On any given platform, exactly one of these pairs is present. The other OS
symbols are **not** defined, not even to `0`.

### QBX64 deviation from QB64-PE

QB64-PE defines *all* of these symbols and sets the non-host ones to `0`. For
example, when QB64-PE runs on macOS, both `MACOSX` and `LINUX` are present in
the preprocessor symbol table (`LINUX` with value `0`). QBX64 only defines the
host-OS symbols. This makes `$IF LINUX THEN` and `$IF NOT LINUX THEN` behave the
same as they do under QB64-PE (both evaluate to false on macOS), but code that
checks `LINUX = 0` explicitly will see `LINUX` as undefined in QBX64 and should
prefer `$IF NOT LINUX THEN` or `$IF LINUX THEN` instead.

## Architecture defines

| Symbol | Meaning |
| -------- | --------- |
| `32BIT` | `1` if the compiler target is 32-bit, otherwise `0` |
| `64BIT` | `1` if the compiler target is 64-bit, otherwise `0` |
| `_ARM_` | `1` if the compiler target is an ARM/ARM64 architecture |

## Runtime defines

Several other preprocessor symbols are initialized by the compiler pipeline for
metacommand state and are not OS/arch flags:

- `_CHECKING_` — set to `1` by default; controlled by `$CHECKING:ON`/`$CHECKING:OFF`
- `_ASSERTS_` / `_ASSERTS_CONSOLE_` — controlled by `$ASSERTS` and `$ASSERTS:CONSOLE`
- `_CONSOLE_` — controlled by `$CONSOLE` / `$CONSOLE:ONLY`
- `_DEBUG_` / `_SOCKETS_` — controlled by `$DEBUG`
- `_ALIGN_` — controlled by `$ALIGN:ON` / `$ALIGN:OFF`; `1` when default UDT alignment is enabled
- `_DEFAULT_ARRAYS_DYNAMIC_` — controlled by `$DYNAMIC` / `$STATIC`
- `_EXPLICIT_` / `_EXPLICITARRAY_` — controlled by `$LET` and `$IF` branches
- `_RESIZE_` / `_RESIZE_MODE_` — controlled by `$RESIZE`
- `_SCREENHIDE_` — controlled by `$SCREENHIDE` / `$SCREENSHOW`

## Example

```vb
$IF WIN THEN
    ' Windows-specific code
$ELSEIF MACOS THEN
    ' macOS-specific code
$ELSEIF LINUX THEN
    ' Linux-specific code
$END IF
```

## Related Files

- `src/compiler/preprocessor.hpp` (`ResetDefines`)
- `doc/extensions/metacommands.md`
