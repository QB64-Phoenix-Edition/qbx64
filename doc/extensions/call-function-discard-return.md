# `CALL` with `FUNCTION` / `DEF FN` (Discard Return Value)

> **QBX64 extension.** The `CALL` statement may be used with user-defined `FUNCTION` and `DEF FN` procedures when the return value is intentionally discarded. Bare function calls at statement level are rejected, matching QB64-PE behavior.

## QB64-PE Baseline

QB64-PE only allows `CALL` with `SUB` procedures. A `FUNCTION` or `DEF FN` must be used in an expression so its return value is consumed:

```vb
FUNCTION AddOne% (n%)
    AddOne% = n% + 1
END FUNCTION

DIM x%
x% = AddOne%(5)   ' ok: return value used
CALL AddOne%(5)    ' QB64-PE error: Expected CALL sub-name
```

## QBX64-Extended Syntax

QBX64 allows `CALL` on a `FUNCTION` or `DEF FN` to call the procedure for its side effects while discarding the return value:

```vb
FUNCTION Tick (BYVAL n AS INTEGER) AS INTEGER
    SHARED counter
    counter = counter + 1
    Tick = n + 1
END FUNCTION

DEF FNTock (BYVAL n AS INTEGER) AS INTEGER
    SHARED counter
    counter = counter + 1
    FNTock = n + 2
END DEF

DIM counter AS INTEGER
counter = 0
CALL Tick(5)       ' counter becomes 1, return value discarded
CALL FNTock(5)     ' counter becomes 2, return value discarded
PRINT counter      ' 2
```

The usual `CALL` syntax rules apply:

```vb
CALL AddOne(5)
CALL AddOne 5      ' parentheses are optional after CALL
```

### Bare function calls are rejected

To stay aligned with QB64-PE and avoid accidental loss of return values, a function used at statement level without `CALL` is an error:

```vb
AddOne 5           ' error: FUNCTION 'AddOne' cannot be called as a statement
AddOne(5)          ' same error
```

Use `CALL` when the return value is intentionally ignored, or assign/use the result in an expression otherwise.

## Notes

- This is a QBX64-specific extension; code that uses `CALL` with a `FUNCTION`/`DEF FN` will not compile with QB64-PE.
- `BYVAL`/`BYREF` parameters and default arguments work the same as in expression-level calls.
- The return value of a `FUNCTION ... BYREF` may also be discarded with `CALL`.

## Related Files / Tests

- `src/compiler/parser.hpp` (`ParseCall`, `ParseAssignOrCall`)
- `src/compiler/semantic_analyzer.hpp` (`AnalyzeCallStmt`)
- `src/compiler/code_generator.hpp` (`GenCallStmt`, `BuildUserCallExpr`)
- `tests/compile_tests/basic/call_function_discard_return.bas`
- `tests/compile_tests/basic/bare_function_call_rejected.bas`
