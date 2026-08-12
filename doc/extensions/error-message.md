# Error Message Function

QBX64 implements the QB64-PE `_ERRORMESSAGE$` function for querying the
description of a runtime error.

## QB64-PE Baseline

```vb
message$ = _ERRORMESSAGE$
message$ = _ERRORMESSAGE$(errorCode%)
```

- `_ERRORMESSAGE$` (no argument) returns the human-readable description of the
  most recent runtime error. When no error is pending, it returns `"No error"`.
- `_ERRORMESSAGE$(errorCode%)` returns the description of the specified error
  code, regardless of whether that error is currently pending.

The error code is an integer value. Passing a string argument is rejected at
compile time with the message:

```
_ERRORMESSAGE$ argument must be numeric
```

## Examples

```vb
$CONSOLE:ONLY
ON ERROR GOTO handler
ERROR 5
END

handler:
PRINT "Error"; ERR; "on line"; _ERRORLINE
PRINT "Description: "; _ERRORMESSAGE$
RESUME NEXT
```

```vb
$CONSOLE:ONLY
' Print the description of error code 5 without raising it.
PRINT _ERRORMESSAGE$(5)   ' prints: Illegal function call
```

## Implementation Notes

- `src/compiler/builtins.hpp` registers `_ERRORMESSAGE$` as a string built-in with
  an argument range of 0 to 1.
- `src/compiler/code_generator.hpp` maps `_ERRORMESSAGE$` to
  `QBX::Error::Message()` and `_ERRORMESSAGE$(n)` to
  `QBX::Error::Message(static_cast<QBX::Error::Code>(n))`.
- `src/compiler/semantic_analyzer.hpp` validates that the optional argument is
  not a string expression.
- `lib/src/qbx_error.hpp` provides `QBX::Error::Message()` and
  `QBX::Error::Message(Code code)`, which return descriptions from
  `QBX::Error::GetMessage()`.

## Related Files / Tests

- `lib/src/qbx_error.hpp`
- `src/compiler/builtins.hpp`
- `src/compiler/code_generator.hpp`
- `src/compiler/semantic_analyzer.hpp`
- `tests/compile_tests/on_error/err_intrinsics_basic.bas`
- `tests/compile_tests/on_error/errormessage_string_arg.bas`
