# Metacommands

QBX64 handles metacommands during preprocessing, before lexing and parsing the active source file.

QBX64 follows QB64-PE as the semantic baseline and currently divides metacommands into three groups: directives with active preprocessing behavior, directives with partial compiler-side behavior, and directives that are accepted for compatibility but not yet wired through to backend/runtime integration.

## Legacy Commented Metacommands

Legacy QBasic-style metacommands are expected to be commented.

Supported legacy directives:

```vb
'$DYNAMIC
'$INCLUDE:'path/to/file.bi'
'$STATIC
REM $INCLUDE:'path/to/file.bi'
```

QBX64 extension:

- The preprocessor accepts both apostrophe and `REM` forms for `$INCLUDE` and `$INCLUDEONCE`.
- This support is intentionally narrow. Other commented metacommands remain comments and do not execute.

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

Notes:

- `$COLOR:0` and `$COLOR:32` auto-include the matching support files from `inc/internal/`.
- `$ERROR` emits a compiler diagnostic during preprocessing.
- `$IF/$ELSEIF/$ELSE/$END IF` are compile-time branch controls, not runtime statements.

## Compatibility-Accepted Directives

These directives are accepted so QB64-PE source parses cleanly through the compiler, but QBX64 does not yet implement their full backend effect:

- `$EMBED`
- `$EXEICON`
- `$FORMAT`
- `$MIDISOUNDFONT`
- `$NOPREFIX`
- `$UNSTABLE`
- `$USELIBRARY`
- `$VERSIONINFO`

Current behavior:

- The preprocessor recognizes these directives and does not reject them as unknown metacommands.
- Full runtime, binary-resource, library-pack, or formatter integration still needs dedicated implementation.

## Related Files

- `src/compiler/preprocessor.hpp`
- `src/compiler/lexer.hpp`
- `src/compiler/token.hpp`
- `tests/compile_tests/preprocessor/`