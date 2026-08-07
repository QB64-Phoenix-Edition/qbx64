# ON ERROR Extensions

This page documents QBX64 extensions to the `ON ERROR` statement beyond the QB64-PE v4.6.0 baseline.

## QB64-PE Topic Basis

- `ON ERROR`
- `ON ERROR GOTO _NEWHANDLER` / `ON ERROR GOTO _LASTHANDLER` (QB64-PE v3.14.1+)

---

## QB64-PE Baseline (supported as-is)

| Form | Behavior |
| --- | --- |
| `ON ERROR GOTO label` | Set the active error handler to _label_. |
| `ON ERROR GOTO 0` | Disable error handling; clear the handler history stack. |
| `ON ERROR GOTO _NEWHANDLER label` | Push the current handler onto the stack and set _label_ as the new handler. |
| `ON ERROR GOTO _LASTHANDLER` | Pop the previous handler from the stack. If the stack is empty, disable handling (equivalent to `GOTO 0`). |

QB64-PE explicitly does **not** support `ON ERROR RESUME NEXT`.

---

## QBX64 Extensions

### 1. `ON ERROR RESUME NEXT`

```vb
ON ERROR RESUME NEXT
```

Silently swallows any runtime error and continues execution at the statement immediately following the one that raised the error. `ERR` is updated to the code of the most recent error.

This is a QBX64 extension. QB64-PE rejects this form.

**Example:**

```vb
ON ERROR RESUME NEXT
ERROR 5
PRINT "survived, err="; ERR   ' prints: survived, err= 5
```

---

### 2. `ON _LOCAL ERROR GOTO label`

```vb
ON _LOCAL ERROR GOTO label
ON _LOCAL ERROR GOTO 0
```

This is a QBX64 extension inspired by PDS 7.1 / VBDOS 1.0 `ON LOCAL ERROR`, but spelled with a leading underscore (`_LOCAL`) to follow the QB64-PE extension naming convention.

`ON _LOCAL ERROR` is only valid inside a `SUB` or `FUNCTION`.

Inside a procedure, `_LOCAL` makes the error handler procedure-scoped:

- The handler overrides the currently active module-level handler while the procedure runs.
- The handler label may be defined inside the same `SUB` or `FUNCTION`.
- The previous handler is restored automatically when the procedure exits, including `EXIT SUB`, `EXIT FUNCTION`, or a normal return.
- `ON _LOCAL ERROR GOTO 0` disables the active local handler for the rest of that procedure, but does not clear the global handler history stack.

At module level, `ON _LOCAL ERROR ...` is rejected with a compile-time error. Use plain `ON ERROR ...` there.

**Example:**

```vb
SUB Demo
    ON _LOCAL ERROR GOTO myHandler
    ERROR 9
    PRINT "err="; ERR
    EXIT SUB

    myHandler:
    PRINT "handler called"
    RESUME NEXT
END SUB
```

---

### 3. `ON _LOCAL ERROR RESUME NEXT`

```vb
ON _LOCAL ERROR RESUME NEXT
```

Equivalent to `ON ERROR RESUME NEXT`, but procedure-scoped when used inside a `SUB` or `FUNCTION`. The setting is automatically restored when the procedure exits.

**Example:**

```vb
ON _LOCAL ERROR RESUME NEXT
ERROR 11
PRINT "survived, err="; ERR   ' prints: survived, err= 11
```

---

## Implementation Notes

- The `_LOCAL` keyword is recognised by a 2-token lookahead in the parser. It is only treated as the `ON _LOCAL ERROR` prefix when the following token is `ERROR`; otherwise `_LOCAL` is treated according to normal identifier/keyword rules.
- `ON _LOCAL ERROR` sets `OnErrorStmt::isLocal = true` in the AST.
- Semantic analysis rejects `ON _LOCAL ERROR` at module scope; it is valid only inside `SUB`/`FUNCTION` bodies.
- Inside a procedure, code generation emits a `QBC::LocalErrorScope` RAII guard that saves the incoming handler and restores it on procedure exit.
- Error handler labels are resolved both at module level and inside `SUB`/`FUNCTION` bodies so that `_LOCAL` handlers can target in-procedure labels.
- Current limitation: handler bodies still execute through module-level thunk functions, so handler code itself cannot directly capture C++ locals from the enclosing procedure. BASIC-visible behavior for the supported tests is preserved.

---

## Related Tests

- `tests/compile_tests/on_error/on_error_resume_next.bas`
- `tests/compile_tests/on_error/on_error_goto_0.bas`
- `tests/compile_tests/on_error/on_local_error_goto.bas`
- `tests/compile_tests/on_error/on_local_error_resume_next.bas`
- `tests/compile_tests/on_error/on_local_error_goto_0.bas`
- `tests/compile_tests/on_error/on_local_error_scope.bas`
- `tests/compile_tests/on_error/on_local_error_module_scope_rejected.bas`
- `tests/compile_tests/on_error/errtest.bas` (push/pop stack with `_NEWHANDLER`/`_LASTHANDLER`)
- `tests/compile_tests/on_error/err_intrinsics_basic.bas` (error intrinsic functions)
