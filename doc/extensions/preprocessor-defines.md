# Built-in Preprocessor Defines

## Overview

QBX64 provides built-in symbols for `$IF`, `$ELSEIF`, and other preprocessor
expressions. Each listed name is defined from the start of a module,
including flags whose value is zero. Names and aliases are case-insensitive
and read-only. An alias shares the value of its canonical name. New QBX64
presets use `_<FEATURE>[_<QUALIFIER>]_`, and integer mode names end in `_MODE_`.
These symbols use a separate namespace from BASIC variables, BASIC `CONST`
declarations, and C++ macros.

## Boolean constants

The preprocessor defines `TRUE` as `-1` and `FALSE` as `0`. Every Boolean
preset uses those values, so predicates such as `WIN = TRUE` and
`NOT _ARRAYS_DYNAMIC_` work with BASIC's bitwise operators. An active
`$LET TRUE = TRUE` produces a read-only error.

`TRUE = DEFINED` and `DEFINED(TRUE)` evaluate to `-1`, while
`TRUE = UNDEFINED` and `UNDEFINED(TRUE)` evaluate to `0`. The same
definition checks apply to `FALSE`, whose value is zero.

QBX64 skips the QB64-PE library guard
`$IF FALSE = UNDEFINED AND TRUE = UNDEFINED THEN`. If the program needs
ordinary BASIC constants named `TRUE` and `FALSE`, declare them outside
that preprocessor guard.

## OS defines

The matching group is `TRUE` (`-1`) and the other groups are `FALSE` (`0`).

| Canonical name | Compatibility aliases | True on |
| --- | --- | --- |
| `WINDOWS` | `WIN` | Windows |
| `MACOS` | `MAC`, `MACOSX` | macOS |
| `LINUX` | | Linux |

These flags identify the compiler platform directly. On macOS, `MACOS`
and its aliases are true and `LINUX` is false. Use a value test such as
`$IF LINUX THEN` or `$IF LINUX = TRUE THEN` to select a platform.

## Architecture defines

| Symbol | Meaning |
| -------- | --------- |
| `32BIT` | `TRUE` if the compiler is 32-bit, otherwise `FALSE` |
| `64BIT` | `TRUE` if the compiler is 64-bit, otherwise `FALSE` |
| `_ARM_` | `TRUE` if the compiler is built for ARM or ARM64, otherwise `FALSE` |

## Compiler identity and version defines

| Symbol | Type / Value | Meaning |
| -------- | -------------- | --------- |
| `_QBX64_` | Boolean | `TRUE` when compiling with QBX64. |
| `VERSION` | Version | The QBX64 compiler version, such as `4.7.5`. Comparisons inspect each numeric component. Use it as text with `$PRINT` and string concatenation. |
| `_QB64PE_` | Boolean | `TRUE` for compatibility with QB64-PE library guards. Use `_QBX64_` to identify QBX64. |

## Metacommand and option state

Each source module starts with these values. Compiler options apply before
the first line. Changes made by active source are visible to subsequent
preprocessor expressions, including through `$INCLUDE`.

| Symbol | Initial value | Source that changes it |
| --- | --- | --- |
| `_ALIGN_` | `FALSE` | `$ALIGN:ON` sets `TRUE` for natural alignment of unqualified `TYPE` declarations. `$ALIGN:OFF` selects packed layout and sets `FALSE`. |
| `_ARRAYS_DYNAMIC_` | `FALSE` | `$DYNAMIC` sets `TRUE` for a dynamic default array mode. `$STATIC` sets `FALSE` for a static default. |
| `_ASSERTS_` | `FALSE` | Both forms of `$ASSERTS` set `TRUE`. |
| `_ASSERTS_CONSOLE_` | `FALSE` | `$ASSERTS:CONSOLE` sets `TRUE`. Plain `$ASSERTS` sets `FALSE`. |
| `_CHECKING_` | `TRUE` | `$CHECKING:ON` sets `TRUE`, and `$CHECKING:OFF` sets `FALSE`. |
| `_CONSOLE_MODE_` / `_CONSOLE_` | `0` | `$CONSOLE` and `$ASSERTS:CONSOLE` request `1`. `$CONSOLE:ONLY` requests `2`. A module keeps the highest mode requested. `_CONSOLE_` is the QB64-PE compatibility alias. |
| `_DEBUG_` | `TRUE` with `-f:DebugInfo=true`, otherwise `FALSE` | `$DEBUG` sets `TRUE` to request native debug information. |
| `_ERRORLOCATION_` | `FALSE` | `$ERRORLOCATION` sets `TRUE` to request source location tracking. |
| `_EXPLICIT_` | `TRUE` with `-e`, otherwise `FALSE` | `OPTION _EXPLICIT` sets `TRUE`. |
| `_EXPLICITARRAY_` | `TRUE` with `-e`, otherwise `FALSE` | `OPTION _EXPLICITARRAY` and `OPTION _EXPLICIT` both set `TRUE`. |
| `_RESIZE_` | `FALSE` | `TRUE` whenever `_RESIZE_MODE_` is nonzero. |
| `_RESIZE_MODE_` | `0` | `$RESIZE` sets `0` for `OFF`, `1` for `ON`, `2` for `STRETCH`, and `3` for `SMOOTH`. |
| `_SCREENHIDE_` | `FALSE` | `$SCREENHIDE` sets `TRUE`, and `$SCREENSHOW` sets `FALSE`. |
| `_SOCKETS_` | `FALSE` | Sets `TRUE` after an `_OPENHOST` or `_OPENCLIENT` call appears in active BASIC source. |

`_SOCKETS_` tracks source order. The lexer recognizes calls with spaces
before `(` and across line continuations. It skips comments, quoted
strings, and `DATA` values. A guard before the first call sees `FALSE`.
`$DEBUG` uses native debug information and does not enable socket use.

## Updating existing guards

| Previous code | Use now |
| --- | --- |
| `_DEFAULT_ARRAYS_DYNAMIC_` | `_ARRAYS_DYNAMIC_` |
| `QBX64` as a preset | `_QBX64_` |
| `LNX` | `LINUX` |
| `$IF WIN = 1 THEN` or `$IF _CHECKING_ = 1 THEN` | Test the flag directly or compare it with `TRUE`. |
| `$IF WIN = DEFINED THEN` for platform detection | `$IF WINDOWS THEN`, or `$IF WIN THEN` for source shared with QB64-PE. |
| `_CONSOLE_` | Prefer `_CONSOLE_MODE_` in new QBX64 code. Both names are supported. |

## Testing Definition Status (DEFINED and UNDEFINED)

Use definition checks to test whether a name is present, regardless of
its value. They take a symbol name and return `-1` or `0`. In ordinary
numeric expressions, an undefined user name evaluates to `0`.

### Function syntax (QBX64 extension)

```vb
$IF DEFINED(MY_FEATURE) THEN
    ' Symbol is defined
$END IF

$IF UNDEFINED(OPTIONAL_SETTING) THEN
    ' Symbol is undefined
$END IF

$IF WIN AND NOT DEFINED(USE_OPENGL) THEN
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

$IF WINDOWS THEN
    ' Windows-specific code
$ELSEIF MACOS THEN
    ' macOS-specific code
$ELSEIF LINUX THEN
    ' Linux-specific code
$END IF
```

## Related Files

- `src/compiler/preproc_presets.hpp`
- `src/compiler/preprocessor.hpp`
- `doc/extensions/metacommands.md`
