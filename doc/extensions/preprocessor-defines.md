# Built-in Preprocessor Defines

## Overview

The QBX64 preprocessor sets a small set of built-in defines that can be used
inside `$IF`/`$ELSEIF` conditions. These are separate from C/C++ host-compiler
macros such as `_WIN32` or `__APPLE__`; they are BASIC-level preprocessor
symbols consumed by `$IF ... THEN`.

## Boolean constants

The preprocessor defines `TRUE` as `-1` and `FALSE` as `0` before reading
source. Both names are read-only. For example, `$LET TRUE = TRUE` produces
an error when it appears in an active branch.

`TRUE = DEFINED` and `DEFINED(TRUE)` evaluate to `-1`, while
`TRUE = UNDEFINED` and `UNDEFINED(TRUE)` evaluate to `0`. The same
definition checks apply to `FALSE`, whose value is zero.

QBX64 skips the QB64-PE library guard
`$IF FALSE = UNDEFINED AND TRUE = UNDEFINED THEN`. If the program needs
ordinary BASIC constants named `TRUE` and `FALSE`, declare them outside
that preprocessor guard.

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

## Compiler identity and version defines

| Symbol | Type / Value | Meaning |
| -------- | -------------- | --------- |
| `_QBX64_` / `QBX64` | `INTEGER` (`-1`) | Set to `-1` (true) when compiling with QBX64. |
| `VERSION` | `STRING` (e.g. `"4.7.0"`) | Semantic version string of the QBX64 compiler. Supports segment-by-segment semantic comparisons in `$IF` expressions (e.g. `$IF VERSION >= 4.7.0 THEN`). |
| `_QB64PE_` | `INTEGER` (`-1`) | Set to `-1` (true) for compatibility with QB64-PE ecosystem libraries that guard features with `$IF _QB64PE_ THEN`. |

## Runtime defines

Several other preprocessor symbols are initialized by the compiler pipeline for
metacommand state and are not OS/arch flags:

- `_CHECKING_` — set to `1` by default; controlled by `$CHECKING:ON`/`$CHECKING:OFF`
- `_ASSERTS_` / `_ASSERTS_CONSOLE_` — controlled by `$ASSERTS` and `$ASSERTS:CONSOLE`
- `_CONSOLE_` — controlled by `$CONSOLE` / `$CONSOLE:ONLY`
- `_DEBUG_` — controlled by `$DEBUG`
- `_SOCKETS_` — automatically defined when socket commands (`_OPENCLIENT(`, `_OPENHOST(`) are used
- `_ALIGN_` — controlled by `$ALIGN:ON` / `$ALIGN:OFF`; `1` when default UDT alignment is enabled
- `_DEFAULT_ARRAYS_DYNAMIC_` — controlled by `$DYNAMIC` / `$STATIC`
- `_EXPLICIT_` / `_EXPLICITARRAY_` — controlled by `$LET` and `$IF` branches
- `_RESIZE_` / `_RESIZE_MODE_` — controlled by `$RESIZE`
- `_SCREENHIDE_` — controlled by `$SCREENHIDE` / `$SCREENSHOW`

## Testing Definition Status (DEFINED and UNDEFINED)

To test whether a preprocessor symbol has been assigned (via `$LET` or built-in presets), QBX64 supports both the legacy QB64-PE relational syntax and a cleaner function-call extension:

### Function syntax (QBX64 extension)

```vb
$IF DEFINED(MY_FEATURE) THEN
    ' Symbol is defined
$END IF

$IF UNDEFINED(OPTIONAL_SETTING) THEN
    ' Symbol is undefined
$END IF

$IF DEFINED(WIN) AND NOT DEFINED(USE_OPENGL) THEN
    ' Composable with NOT, AND, OR, XOR
$END IF
```

### Relational syntax (QB64-PE compatibility)

```vb
$IF MY_FEATURE = DEFINED THEN
    ' Supported for compatibility
$END IF

$IF OPTIONAL_SETTING = UNDEFINED THEN
    ' Supported for compatibility
$END IF
```

## Example

```vb
$IF NOT DEFINED(VERSION) OR VERSION < 4.7.0 THEN
    $ERROR 'QBX64 version 4.7.0 or higher is required'
$END IF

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
