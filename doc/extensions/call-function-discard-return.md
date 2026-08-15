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

The `CALL` syntax follows QB64-PE rules: arguments must be enclosed in parentheses, but no-argument procedures can be called without parentheses:

```vb
CALL AddOne(5)
CALL AddOne 5      ' error: arguments must be enclosed in parentheses
CALL MySub         ' ok: no arguments, no parentheses
CALL MySub()       ' error: empty parentheses are not allowed
```

### Parentheses around arguments are not a "pass by value" operator

The outer `(` `)` after `CALL` are the argument-list delimiters, not an expression grouping. A single `BYREF` argument passed with `CALL Sub(x)` is still passed by reference, while an inner set of parentheses forces pass by value:

```vb
SUB Touch (BYREF n AS INTEGER)
    n = n + 1
END SUB

DIM x%
x% = 10
CALL Touch(x%)     ' x% becomes 11 (passed by reference)
CALL Touch((x%))   ' x% stays 11 (inner parentheses make a value copy)
```

The same rule applies when `CALL` is used with a `FUNCTION`/`DEF FN` to discard the return value.

### Function/DEF FN calls in expressions also require parentheses

This applies to expression-level calls as well: a `FUNCTION`/`DEF FN` used in an expression must have its arguments enclosed in parentheses. Bare `foo bar` is rejected.

```vb
FUNCTION AddOne (BYREF n AS INTEGER) AS INTEGER
    n = n + 1
    AddOne = n
END FUNCTION

DIM x%
x% = 10
PRINT AddOne(x%)     ' x% becomes 11 (passed by reference)
PRINT x%
PRINT AddOne((x%))   ' x% stays 11 (inner parentheses make a value copy)
PRINT x%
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
- `tests/compile_tests/procedures/call_function_discard_return.bas`
- `tests/compile_tests/procedures/call_parens_not_byval.bas`
- `tests/compile_tests/procedures/call_arguments_require_parens.bas`
- `tests/compile_tests/procedures/expression_parens_not_byval.bas`
- `tests/compile_tests/procedures/expression_function_requires_parens.bas`
- `tests/compile_tests/procedures/bare_function_call_rejected.bas`
