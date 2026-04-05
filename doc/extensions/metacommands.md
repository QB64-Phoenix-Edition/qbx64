# Metacommands

QBX64 handles metacommands during preprocessing, before lexing and parsing the active source file.

QBX64 follows QB64-PE as the semantic baseline and currently divides metacommands into three groups: directives with active preprocessing behavior, directives with partial compiler-side behavior, and directives that are accepted for compatibility but not yet wired through to backend/runtime integration.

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
- Legacy `$FORMAT` is also accepted in both forms.

## Fully Processed Directives

These directives are recognized and acted on by the current compiler pipeline:

- `$ASSERTS`
- `$ASSERTS:CONSOLE`
- `$CHECKING`
- `$CHECKING:ON`
- `$CHECKING:OFF`
- `$COLOR:0`
- `$COLOR:32`
- `$CONSOLE`
- `$CONSOLE:ONLY`
- `$DEBUG`
- `$DYNAMIC`
- `$ELSE`
- `$ELSEIF ... THEN`
- `$END IF`
- `$ENDIF`
- `$ERROR`
- `$IF ... THEN`
- `$INCLUDE`
- `$INCLUDEONCE`
- `$LET`
- `$RESIZE`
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

- `$COLOR:0` and `$COLOR:32` auto-include the matching support files from `inc/internal/`.
- `$ERROR` emits a compiler diagnostic during preprocessing.
- `$IF/$ELSEIF/$ELSE/$END IF` are compile-time branch controls, not runtime statements.
- `$USELIBRARY:'name'` resolves and includes library sources from the compiler-distributed `inc/` tree.
- `$FORMAT` is surfaced through compiler services so the IDE can decide whether to invoke formatting.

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
- `tests/compile_tests/preprocessor/`
