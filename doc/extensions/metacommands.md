# Metacommands

QBX64 handles metacommands during preprocessing, before lexing and parsing the active source file.

Most of the metacommands listed below are standard QB64-PE directives. This page primarily documents QBX64-specific behavior and support details, particularly `$USELIBRARY` resolution and `$FORMAT` support. Standard metacommands are included for completeness so that the QBX64-specific interactions are visible in context.

## Legacy Metacommands

QBX64 accepts `$DYNAMIC`, `$INCLUDE`, and `$STATIC` after an apostrophe or `REM`, following the DOS BASIC syntax. It also accepts their bare forms. `$FORMAT:ON` and `$FORMAT:OFF` are formatter directives that use the QB64-PE comment syntax only.

```vb
'$DYNAMIC
'$INCLUDE:'path/to/file.bi'
'$STATIC
REM $INCLUDE:'path/to/file.bi'

$DYNAMIC
$INCLUDE:'path/to/file.bi'
$STATIC
```

Other compiler metacommands use bare syntax. In an include file, `$INCLUDEONCE` marks the file for single inclusion and `'$INCLUDEONCE` is a comment.

## Formatter Directive

QB64-PE's `$FORMAT` directive controls formatting in the IDE and with the `-y` command-line option. It must follow an apostrophe or `REM` comment and does not affect compiled programs. Bare `$FORMAT` is rejected.

```vb
' $FORMAT:OFF
DATA 10,   20,   30
' $FORMAT:ON
```

## String Literals in Metacommands

String arguments to metacommands should be written with **single quotes** (`'`).
Doubled quotes inside a string are escaped in the usual BASIC way (`''` becomes
one quote character). Double quotes are also accepted for compatibility, but
single quotes are the canonical style used throughout QBX64 tests and examples.

```vb
$LET PLATFORM_NAME = 'QBX64'
$PRINT 'Building ' + PLATFORM_NAME
$WARNING 'deprecated path used'
$ERROR 'preprocessor check failed'
$INCLUDE:'common.bi'
```

## Fully Processed Directives

These directives are recognized and acted on by the current compiler pipeline:

- `$ALIGN:ON`
- `$ALIGN:OFF`
- `$ASSERTS`
- `$ASSERTS:CONSOLE`
- `$CHECKING:ON`
- `$CHECKING:OFF`
- `$COLOR:0`
- `$COLOR:32`
- `$CONSOLE`
- `$CONSOLE:ONLY`
- `$DEBUG`
- `$DYNAMIC`
- `$ERRORLOCATION`
- `$ELSE`
- `$ELSEIF ... THEN`
- `$END IF`
- `$ENDIF`
- `$ERROR`
- `$FORMAT:ON`
- `$FORMAT:OFF`
- `$IF ... THEN`
- `$INCLUDE`
- `$PRINT expr`
- `$WARNING expr`
- `$INCLUDEONCE`
- `$LET`
- `$RESIZE:ON`
- `$RESIZE:OFF`
- `$RESIZE:STRETCH`
- `$RESIZE:SMOOTH`
- `$SCREENHIDE`
- `$SCREENSHOW`
- `$STATIC`
- `$UNSTABLE` (supported feature opt-in, e.g. `$UNSTABLE:TYPEFIELDS`, `$UNSTABLE:HTTP`, `$UNSTABLE:MIDI`)
- `$USELIBRARY`
- `$VERSIONINFO` (Win32 PE `VERSIONINFO` + Common Controls v6 manifest, macOS Mach-O `__TEXT,__info_plist`, ELF `.qbx64_versioninfo` section)
- `$EXEICON` (Win32 PE icon resource + automatic cross-platform runtime window icon on Windows, Linux/X11, and macOS)
- `$EMBED`

Notes:

- `$ALIGN:ON` / `$ALIGN:OFF` controls the default memory layout for `TYPE` definitions that appear after it in the same source file. `$ALIGN:ON` makes unqualified `TYPE` declarations use natural alignment (`_ALIGNED`) and sets `_ALIGN_` to `TRUE`. `$ALIGN:OFF` restores packed layout (`_PACKED`) and sets `_ALIGN_` to `FALSE`. An explicit `_ALIGNED` or `_PACKED` modifier overrides the current setting. See [UDT packing](udt-packing.md) for both modifier placements.
- `$CHECKING:ON` / `$CHECKING:OFF`, `$RESIZE:ON` / `$RESIZE:OFF` / `$RESIZE:STRETCH` / `$RESIZE:SMOOTH`, `$COLOR:0` / `$COLOR:32`, and `$FORMAT:ON` / `$FORMAT:OFF` require an explicit argument; a bare metacommand is a syntax error.
- `$COLOR:0` and `$COLOR:32` auto-include the matching support files from `inc/`.
- `$DEBUG` sets `_DEBUG_` to `TRUE` and requests native debug information (`-g`) for a debugger such as LLDB. See [preprocessor defines](preprocessor-defines.md) for the flags and their defaults.
- `$ERROR` emits a compiler diagnostic during preprocessing.
- `$ERRORLOCATION` enables per-statement source-line tracking and sets `_ERRORLOCATION_` to `TRUE` for use in `$IF` blocks. The code generator emits `QBX::Error::SetLineInfo` before each runtime statement, so `_ERRORLINE` reflects the current line even when an error is raised in the middle of a statement.
- `$IF/$ELSEIF/$ELSE/$END IF` are compile-time branch controls, not runtime statements.
- `$PRINT expr` and `$WARNING expr` are QBX64-specific diagnostic directives. They evaluate `expr` using the same preprocessor expression evaluator as `$LET` and `$IF`, and emit a note or warning diagnostic, respectively. They are skipped inside inactive `$IF` branches. The expression must be present.
- `$USELIBRARY:'name'` resolves and includes library sources from the compiler-distributed `inc/` tree.
- `$FORMAT:ON` / `$FORMAT:OFF` controls source formatting (for example via `-y`) and must appear in an apostrophe or `REM` comment. It has no effect on compiled programs; bare `$FORMAT` is not a supported metacommand.

## Preprocessor Conditional Expressions ($IF / $ELSEIF)

Preprocessor expressions support integer and string operations, definition
checks, and version comparisons.

Numeric expressions use signed 32-bit integers and BASIC bitwise operators.
A conditional expression treats zero and empty strings as false and any
nonzero integer or nonempty string as true. Use `+` to concatenate strings.
Comparisons between ordinary strings and numbers produce a diagnostic.

Preprocessor expressions use the same comparison spellings as BASIC
expressions. `<=`, `>=`, and `<>` also accept `=<`, `=>`, and `><`,
respectively. Spaces and tabs can separate the two characters on the same
physical line. For example, `$IF VERSION > = 4.7.0 THEN` is equivalent to
`$IF VERSION >= 4.7.0 THEN`.

### Function-Style `DEFINED()` and `UNDEFINED()` (QBX64 Extension)

In baseline QB64-PE, testing whether a preprocessor variable has been defined requires binary relational comparisons against the `DEFINED` and `UNDEFINED` keywords:

```vb
$IF MY_FLAG = DEFINED THEN
    ' Symbol is defined
$END IF

$IF MY_FLAG = UNDEFINED THEN
    ' Symbol is not defined
$END IF
```

QBX64 fully supports this relational syntax (as well as `MY_FLAG <> DEFINED`), but extends the grammar to support function-call syntax:

```vb
$IF DEFINED(MY_FLAG) THEN
    ' Symbol is defined
$END IF

$IF UNDEFINED(MY_FLAG) THEN
    ' Symbol is not defined
$END IF
```

#### Advantages of Function Syntax

- **Composable with Logical Operators**: `DEFINED(sym)` and `UNDEFINED(sym)` parse as primary boolean expressions returning `-1` (true) or `0` (false), allowing direct composition with `NOT`, `AND`, `OR`, and `XOR`:

  ```vb
  $IF DEFINED(FEATURE_A) AND NOT DEFINED(FEATURE_B) THEN
      ' Activated only when FEATURE_A is defined and FEATURE_B is undefined
  $END IF
  ```

- **Cleaner Nested Conditions**: Avoids awkward syntax when combining multiple definition guards and relational conditions in a single `$IF` directive.

### Semantic Version Comparisons (QBX64 Extension)

QB64-PE programs frequently guard language features using version checks such as `$IF VERSION < 1.22.12 THEN`. Standard ASCII string comparisons produce incorrect results for version numbers with differing component counts or multi-digit minor/patch numbers (e.g. `'1.5' > '1.22'` because character `'5'` > `'2'`).

QBX64 includes native semantic version comparison:

- Unquoted dotted numeric literals such as `1.2.34` and `v3.14.1` are version values, as is the `VERSION` preset.
- When either operand is a version, relational comparisons use numeric components and pad with trailing zeroes. For example, `1.2` equals `1.2.0`, and `VERSION >= '4.7.0'` is a version comparison.
- A version can be compared with another version, a nonnegative integer, or text containing valid version components. `$LET` preserves the version type when copying a value. Concatenation produces ordinary text.
- Two ordinary strings compare as text. For example, `'001'` and `'1'` are distinct, and `'3.14.1'` sorts before `'3.9.0'` as text.

```vb
$IF VERSION < 4.7.0 THEN
    $ERROR 'This library requires QBX64 version 4.7.0 or higher'
$END IF
```

## Deprecated & Rejected Directives

These QB64-PE legacy directives were deprecated upstream and are explicitly rejected at compile time in QBX64:

- `$MIDISOUNDFONT` (deprecated in QB64-PE v3.14.0): rejected with a diagnostic directing callers to `_MIDISOUNDBANK`.
- `$NOPREFIX` (deprecated in QB64-PE v4.0.0): rejected with a diagnostic requiring underscore-prefixed QB64 extensions.

## Related Files

- `src/compiler/preprocessor.hpp`
- `src/compiler/lexer.hpp`
- `src/compiler/token.hpp`
- `doc/extensions/preprocessor-defines.md`
- `tests/compile_tests/preprocessor/`
