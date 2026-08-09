# CONST Parameter Modifier

> **QBX64 extension.** The `CONST` keyword may be used as a parameter modifier in `SUB`, `FUNCTION`, and `DEF FN` parameter lists. QB64-PE does **not** support `CONST` as a parameter modifier.

## QB64-PE Baseline

QB64-PE supports `CONST` declarations at module level and inside `SUB`/`FUNCTION` bodies, but it does not support `CONST` as a modifier on procedure parameters:

```vb
SUB Show (CONST n AS INTEGER)   ' Not supported in QB64-PE
```

## QBX64 Extension

In QBX64, a parameter may be declared with an optional `CONST` modifier, optionally combined with `BYVAL` or `BYREF`:

```vb
SUB | FUNCTION | DEF FN name ([CONST] [BYVAL | BYREF] param [AS type] [= defaultExpr], ...)
```

- `CONST` makes the parameter read-only inside the procedure body.
- In `SUB`/`FUNCTION` parameter lists, `CONST` without an explicit mode is treated as `CONST BYREF`.
- In `DEF FN` parameter lists, `CONST` without an explicit mode is treated as `CONST BYVAL` (matching `DEF FN`'s default `BYVAL` semantics).
- `CONST` may be combined explicitly:
  - `CONST BYVAL n AS INTEGER` — a read-only local copy.
  - `CONST BYREF arr() AS INTEGER` — a read-only reference to the caller's array.

## Restrictions

A `CONST` parameter cannot be used in any context that would modify it:

- It cannot be the target of an assignment.
- It cannot be the target of `INPUT` or `READ`.
- It cannot appear in `SWAP`.
- It cannot be the control variable of a `FOR` loop.
- A `CONST` array parameter cannot be `REDIM`ed or `ERASE`d.
- A `CONST` array parameter cannot be passed to a non-`CONST` `BYREF` array parameter.

A `CONST` scalar argument (a `CONST` parameter, a `CONST` variable, a literal, or any scalar expression) may be passed to a non-`CONST` `BYREF` scalar parameter. The compiler emits a temporary copy, so the original `CONST` value is protected. This matches the existing QB64-PE behavior for passing literals and expressions to non-`CONST` `BYREF` scalars.

## Examples

### Read-only scalar parameter

```vb
SUB Show (CONST n AS INTEGER)
    PRINT n
    ' n = n + 1   ' error: cannot assign to a CONST parameter
END SUB

Show 42
```

### Temporary copy when passing a CONST scalar to a non-CONST BYREF routine

```vb
SUB Mutate (BYREF x AS INTEGER)
    x = x + 1
    PRINT "inside:"; x
END SUB

SUB Proxy (CONST BYREF p AS INTEGER)
    Mutate p        ' a temporary copy of p is passed
    PRINT "after:"; p
END SUB

Proxy 10            ' prints inside: 11, then after: 10
```

### Passing a `CONST` variable to a non-`CONST` `BYREF` scalar

```vb
CONST x% = 5

SUB Mutate (BYREF y%)
    y% = y% + 1
    PRINT "inside:"; y%
END SUB

Mutate x%
PRINT "after:"; x%   ' still 5; a temporary copy was passed
```

### Read-only array parameter

```vb
SUB Show (CONST arr() AS INTEGER)
    PRINT arr(1)
    ' arr(1) = 0    ' error: cannot modify an element of a CONST array parameter
END SUB

DIM a(0 TO 2) AS INTEGER
a(1) = 123
Show a()
```

### CONST in a DEF FN parameter list

```vb
DEF FNInc (CONST x%) = x% + 1

PRINT FNInc(5)      ' 6
```

## Related Files / Tests

- `src/compiler/parser.hpp` (`ParseOneParam`)
- `src/compiler/semantic_analyzer.hpp` (`IsConstExpression`, `IsByRefArgumentValid`, `CheckLvalue`)
- `src/compiler/code_generator.hpp` (`RequiresByRefTemp`, `BuildCallArg`, `EmitParamType`)
- `tests/compile_tests/const_param/*.bas`
