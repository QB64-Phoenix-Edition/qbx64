# Error Location Functions

QBX64 tracks the source location of the most recent runtime error. The
`$ERRORLOCATION` metacommand enables per-statement tracking so that these
functions are accurate even when an error is raised inside a statement.

## QB64-PE Baseline

The following functions are supported as in QB64-PE:

| Function | Returns |
| --- | --- |
| `_ERRORLINE` | Line number in the current source file where the error occurred. |
| `_INCLERRORLINE` | Line number in the included file where the error occurred. |
| `_INCLERRORFILE$` | Name of the included file in which the error occurred. |

## QBX64 Extension

### `_ERRORFILE$`

```vb
fileName$ = _ERRORFILE$
```

`_ERRORFILE$` returns the name of the main source file (the file that was
compiled) where the error occurred. It pairs with `_ERRORLINE`, which gives the
line number inside that file.

When an error originates in an `$INCLUDE` file, `_ERRORFILE$` still names the
main program file, while `_INCLERRORFILE$` names the include file. This makes it
possible to identify the top-level source file even when code is split across
multiple files.

## Examples

```vb
$CONSOLE:ONLY
$ERRORLOCATION
ON ERROR GOTO handler
ERROR 5
END

handler:
PRINT "Error in: "; _ERRORFILE$
PRINT "Line:       "; _ERRORLINE
RESUME NEXT
```

With an include file:

```vb
' main.bas
$CONSOLE:ONLY
$ERRORLOCATION
ON ERROR GOTO handler
$INCLUDE:'helper.bi'
END

handler:
PRINT "Main file:  "; _ERRORFILE$
PRINT "Include:    "; _INCLERRORFILE$
PRINT "Main line:  "; _ERRORLINE
PRINT "Include line:"; _INCLERRORLINE
RESUME NEXT
```

```vb
' helper.bi
ERROR 7
```

## `$ERRORLOCATION` Metacommand

`$ERRORLOCATION` is required for `_ERRORLINE` and `_ERRORFILE$` to report the
location where the error originated. Without it, the error location is only
recorded when the runtime explicitly checks for an error, which may be a later
statement than the one that caused it.

When `$ERRORLOCATION` is active, the code generator emits a call to
`QBX::Error::SetLineInfo` before each runtime statement. The runtime stores:

- `errorLine` / `errorFile` -- the main source line and file.
- `includeErrorLine` / `includeErrorFile` -- the included source line and file,
  or the same as the main file for code that is not in an include.

## Implementation Notes

- `QBX::Error::File()` returns `errorFile`.
- `QBX::Error::IncludedFile()` returns `includeErrorFile`.
- `QBX::Error::Line()` returns `errorLine`.
- `QBX::Error::IncludedLine()` returns `includeErrorLine`.
- `_ERRORFILE$` is a string built-in (`BuiltinId::ErrorFile`) that maps to
  `QBX::Error::File()` in `src/compiler/code_generator.hpp`.
- `_ERRORFILE$` is promoted to the main `QBC_KEYWORD_LIST` so it is tokenized
  as a keyword like `_ERRORLINE` and `_INCLERRORFILE$`.

## Current Boundary

- `_ERRORFILE$` and `_INCLERRORFILE$` return the path as recorded by the
  preprocessor. For includes, this is the resolved file path.
- These functions are only meaningful inside an active error handler or after
  an `ERR` value has been set.

## Related Files / Tests

- `lib/src/qbx_error.hpp`
- `src/compiler/preprocessor.hpp`
- `src/compiler/code_generator.hpp`
- `src/compiler/builtins.hpp`
- `tests/compile_tests/preprocessor/errorlocation_line.bas`
- `tests/compile_tests/preprocessor/errorlocation_file.bas`
- `tests/compile_tests/preprocessor/errorlocation_include.bas`
