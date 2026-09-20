# Error Handling Extensions and Error Location Tracking

QBX64 extends QuickBASIC and QB64-PE structured and unstructured error handling with `RESUME NEXT` support, procedure-scoped local error handling (`ON _LOCAL ERROR`), and comprehensive error-location tracking functions (`_ERRORFILE$`).

---

## 1. `ON ERROR RESUME NEXT`

### QB64-PE Baseline

QB64-PE supports `ON ERROR GOTO label`, `ON ERROR GOTO 0`, and the handler history stack (`_NEWHANDLER` / `_LASTHANDLER`), but explicitly rejects `ON ERROR RESUME NEXT`.

### Extended Syntax

```basic
ON ERROR RESUME NEXT
```

Silently swallows runtime errors and immediately resumes execution at the statement following the one that raised the error. `ERR` is updated to the code of the most recent error.

```basic
ON ERROR RESUME NEXT
ERROR 5
PRINT "survived, err="; ERR   ' prints: survived, err= 5
```

---

## 2. Procedure-Scoped Error Handlers (`ON _LOCAL ERROR`)

### Extended Syntax

Inspired by Microsoft PDS 7.1 and VBDOS 1.0 `ON LOCAL ERROR`, but prefixed with an underscore (`_LOCAL`) in accordance with QB64 extension conventions:

```basic
SUB | FUNCTION ...
    ON _LOCAL ERROR GOTO <label>
    ON _LOCAL ERROR RESUME NEXT
    ON _LOCAL ERROR GOTO 0
END SUB | END FUNCTION
```

- **Procedure Scope**: The handler is active only while the enclosing `SUB` or `FUNCTION` is running.
- **Local Target Labels**: The target handler label may be defined inside the procedure itself.
- **Automatic Cleanup**: When the procedure exits (via `EXIT SUB`, `EXIT FUNCTION`, or normal return), the previous outer or module-level error handler is automatically restored.
- **Local Disable**: `ON _LOCAL ERROR GOTO 0` disables local handling for the rest of that procedure without clearing the global handler history stack.
- **Compile-Time Validation**: Attempting to use `ON _LOCAL ERROR` at module scope is rejected at compile time.

```basic
SUB Demo
    ON _LOCAL ERROR GOTO myHandler
    ERROR 9
    PRINT "err="; ERR
    EXIT SUB

myHandler:
    PRINT "local handler called"
    RESUME NEXT
END SUB
```

---

## 3. Error Location Tracking (`_ERRORFILE$`, `$ERRORLOCATION`)

### Functions

QBX64 provides built-in functions to determine the exact source location of the most recent runtime error:

| Function | Description |
| --- | --- |
| `_ERRORFILE$` | Name/path of the top-level main source file where the error occurred. |
| `_ERRORLINE` | Line number in the main source file where the error occurred. |
| `_INCLERRORFILE$` | Name/path of the `$INCLUDE` file where the error occurred (or main file if not in an include). |
| `_INCLERRORLINE` | Line number in the `$INCLUDE` file where the error occurred. |

### `$ERRORLOCATION` Metacommand

By default, the compiler optimizes line information tracking. Adding `$ERRORLOCATION` activates per-statement location tracking, ensuring that `_ERRORLINE`, `_ERRORFILE$`, `_INCLERRORLINE`, and `_INCLERRORFILE$` accurately report the line of the faulting statement even when an error occurs mid-statement.

```basic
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

---

## Related Tests

- `tests/compile_tests/error/on_error_resume_next.bas`
- `tests/compile_tests/error/on_local_error_goto.bas`
- `tests/compile_tests/error/on_local_error_goto_0.bas`
- `tests/compile_tests/error/on_local_error_resume_next.bas`
- `tests/compile_tests/error/on_local_error_scope.bas`
- `tests/compile_tests/error/on_local_error_module_scope_rejected.bas`
- `tests/compile_tests/error/err_intrinsics_basic.bas`
- `tests/compile_tests/preprocessor/errorlocation_file.bas`
- `tests/compile_tests/preprocessor/errorlocation_include.bas`
- `tests/compile_tests/preprocessor/errorlocation_line.bas`
