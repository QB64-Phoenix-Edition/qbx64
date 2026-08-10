# Metacommands

QBX64 handles metacommands during preprocessing, before lexing and parsing the active source file.

Most of the metacommands listed below are standard QB64-PE directives. This page primarily documents QBX64-specific behavior and deviations from the QB64-PE baseline, particularly the `$USELIBRARY` resolution and the `$FORMAT` compiler-service hook used by the IDE. Standard metacommands are included for completeness so that the QBX64-specific interactions are visible in context.

## Legacy Metacommands

Legacy QBasic-style metacommands are accepted in both commented and non-commented form.

Supported legacy directives:

```vb
'$DYNAMIC
'$INCLUDE:'path/to/file.bi'
'$STATIC
REM $INCLUDE:'path/to/file.bi'

$DYNAMIC
$INCLUDE:'path/to/file.bi'
$STATIC
```

QBX64 extension:

- The preprocessor accepts both apostrophe and `REM` forms for legacy metacommands.
- It also accepts the non-commented forms of the legacy directives (`$DYNAMIC`, `$STATIC`, `$INCLUDE`, and `$FORMAT`) as an extension; they are processed exactly like their `'`/`REM` prefixed counterparts.

## String Literals in Metacommands

String arguments to metacommands should be written with **single quotes** (`'`).
Doubled quotes inside a string are escaped in the usual BASIC way (`''` becomes
one quote character). Double quotes are also accepted for compatibility, but
single quotes are the canonical style used throughout QBX64 tests and IDE
sources.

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
- `$USELIBRARY`
- `$VERSIONINFO` (metadata captured; resource wiring on Windows builds)
- `$EXEICON` (icon path captured; resource wiring on Windows builds)
- `$EMBED`

Notes:

- `$ALIGN:ON` / `$ALIGN:OFF` controls the default memory layout for `TYPE` definitions that appear after it in the same source file. `$ALIGN:ON` makes unqualified `TYPE` declarations use natural alignment (`_ALIGNED`); `$ALIGN:OFF` restores the default packed layout (`_PACKED`). Explicit `TYPE _ALIGNED` and `TYPE _PACKED` always override the current `$ALIGN` setting. It also sets the `_ALIGN_` preprocessor flag to `1`/`0` for use in `$IF` blocks. See `doc/extensions/udt-packing.md` for details.
- `$CHECKING:ON` / `$CHECKING:OFF`, `$RESIZE:ON` / `$RESIZE:OFF` / `$RESIZE:STRETCH` / `$RESIZE:SMOOTH`, `$COLOR:0` / `$COLOR:32`, and `$FORMAT:ON` / `$FORMAT:OFF` require an explicit argument; a bare metacommand is a syntax error.
- `$COLOR:0` and `$COLOR:32` auto-include the matching support files from `inc/internal/`.
- `$DEBUG` sets the `_DEBUG_` preprocessor flag and requests debug-info emission (`-g`) in the compiled binary. Unlike QB64-PE, QBX64 does not define `_SOCKETS_` for `$DEBUG`; the debugger will be an external tool such as lldb.
- `$ERROR` emits a compiler diagnostic during preprocessing.
- `$ERRORLOCATION` enables per-statement source-line tracking; it also defines `_ERRORLOCATION_` for use in `$IF` blocks. The code generator emits `QBX::Error::SetLineInfo` before each runtime statement, so `_ERRORLINE` reflects the current line even when an error is raised in the middle of a statement.
- `$IF/$ELSEIF/$ELSE/$END IF` are compile-time branch controls, not runtime statements.
- `$PRINT expr` and `$WARNING expr` are QBX64-specific diagnostic directives. They evaluate `expr` using the same preprocessor expression evaluator as `$LET` and `$IF`, and emit a note or warning diagnostic, respectively. They are skipped inside inactive `$IF` branches. The expression must be present.
- `$USELIBRARY:'name'` resolves and includes library sources from the compiler-distributed `inc/` tree.
- `$FORMAT:ON` / `$FORMAT:OFF` is surfaced through compiler services so the IDE can decide whether to invoke formatting.

## Compatibility-Accepted Directives

These directives are intentionally deprecated in QBX64 and scheduled for removal:

- `$MIDISOUNDFONT`
- `$NOPREFIX`

Current behavior:

- The preprocessor recognizes these directives and does not reject them as unknown metacommands.
- QBX64 treats these deprecated directives as unsupported.

## Related Files

- `src/compiler/preprocessor.hpp`
- `src/compiler/lexer.hpp`
- `src/compiler/token.hpp`
- `doc/extensions/preprocessor-defines.md`
- `tests/compile_tests/preprocessor/`
