# Procedure Parameter Modifiers, Default Arguments, and CONST Parameters

> **QBX64 extension.** `BYVAL`/`BYREF` parameter-mode keywords, `CONST` parameter modifiers, and default argument values are supported in user-defined `SUB`, `FUNCTION`, and `DEF FN` parameter lists. QB64-PE does **not** support `BYVAL` or `BYREF` inside user `SUB`/`FUNCTION` definitions, does not support `CONST` as a parameter modifier, does not support `DEF FN` at all, and does not support default parameter values; in QB64-PE these modifiers are only allowed inside `DECLARE LIBRARY` blocks.

## QB64-PE Baseline

QB64-PE accepts parameter declarations of the form:

```vb
SUB PrintSum (n AS INTEGER, m AS INTEGER)
```

It rejects `BYVAL` inside user `SUB`/`FUNCTION` definitions:

```vb
SUB PrintSum (BYVAL n AS INTEGER)            ' BYVAL can currently only be used with DECLARE LIBRARY
```

It also rejects default values:

```vb
FUNCTION AddNumbers (a AS INTEGER, b = 10)    ' Expected )
```

## QBX64-Extended Syntax

```vb
SUB | FUNCTION | DEF FN name ([CONST] [BYVAL | BYREF] param [AS type] [= defaultExpr], ...)
```

- Parameters are `BYREF` by default (the caller's variable can be modified by the procedure).
- `BYVAL` makes a local copy; changes inside the procedure do not affect the caller.
- `BYVAL` and `BYREF` parameters may have a default expression. Missing arguments at call sites are filled in from left to right.
- `BYREF` arguments may be any expression. Non-lvalue arguments (literals, arithmetic expressions, function results, or parenthesized variables) are passed through a temporary copy; the compiler emits a warning so the caller knows the original value is protected.
- `CONST` marks a parameter as read-only inside the procedure.
  - In `SUB`/`FUNCTION` parameter lists, `CONST` without an explicit `BYVAL`/`BYREF` is treated as `CONST BYREF`.
  - In `DEF FN` parameter lists, `CONST` without an explicit mode is treated as `CONST BYVAL` (matching `DEF FN`'s default `BYVAL` semantics).
  - `CONST` may also be combined explicitly, e.g. `CONST BYVAL n AS INTEGER` or `CONST BYREF arr() AS INTEGER`.

## CONST Parameter Restrictions

A `CONST` parameter (or any element/member of a `CONST` array/UDT parameter) cannot be used in a way that would modify it:

- It cannot appear on the left-hand side of an assignment.
- It can be passed to a non-`CONST` `BYREF` *scalar* parameter; the compiler emits a temporary copy, so the original `CONST` value cannot be modified. This applies to any `CONST` scalar argument, including a `CONST` parameter, a `CONST` variable, or a literal/expression, and matches the existing QB64-PE behavior for passing literals and expressions to non-`CONST` `BYREF` scalars.
- It cannot be passed to a non-`CONST` `BYREF` array parameter (a deep copy would be required).
- It cannot be used as the target of `INPUT`/`READ`.
- It cannot be used in `SWAP`.
- It cannot be used as the control variable of a `FOR` loop.
- A `CONST` array parameter cannot be `REDIM`ed or `ERASE`d.

## Examples

### `BYVAL` prevents caller modification

```vb
SUB Modify (BYVAL n AS INTEGER)
    n = n + 1
    PRINT n
END SUB

DIM x AS INTEGER
x = 5
Modify x
PRINT x       ' still 5
```

### `BYVAL` with default argument

```vb
FUNCTION AddNumbers (BYVAL a AS INTEGER, BYVAL b AS INTEGER = 10) AS LONG
    AddNumbers = a + b
END FUNCTION

PRINT AddNumbers(3)     ' 13
PRINT AddNumbers(3, 4)  ' 7
```

### `BYREF` binds to lvalues directly

```vb
SUB Touch (BYREF x AS INTEGER)
    x = x + 1
END SUB

DIM y AS INTEGER
y = 5
Touch y
PRINT y       ' 6
```

### `BYREF` with non-lvalue arguments creates a temporary

```vb
SUB Touch (BYREF x AS INTEGER)
    x = x + 1
END SUB

DIM y AS INTEGER
y = 5
Touch 5             ' warning: literal passed to BYREF parameter ...
Touch y + 1         ' warning: expression passed to BYREF parameter ...
Touch ((y))         ' no warning; the parentheses explicitly protect y
' or: CALL Touch((y))
```

### `BYREF` default values are allowed

```vb
SUB Touch (BYREF x AS INTEGER = 1)
    x = x + 1
END SUB

Touch             ' warning: using default value for BYREF parameter ...
                  ' x starts as 1 inside the SUB, but the caller's variable is unaffected
```

### `CONST` read-only parameter

```vb
SUB Show (CONST n AS INTEGER)
    PRINT n
    ' n = n + 1   ' error: cannot assign to a CONST parameter
END SUB

Show 42
```

### `CONST` scalar passed to non-`CONST` `BYREF` creates a temporary

```vb
SUB Mutate (BYREF x AS INTEGER)
    x = x + 1
    PRINT "inside:"; x
END SUB

SUB Proxy (CONST BYREF p AS INTEGER)
    Mutate p        ' a temporary copy of p is passed to Mutate
    PRINT "after:"; p
END SUB

Proxy 10            ' prints inside: 11, then after: 10
```

### A `CONST` variable passed to a non-`CONST` `BYREF` scalar

```vb
CONST x% = 5

SUB Mutate (BYREF y%)
    y% = y% + 1
    PRINT "inside:"; y%
END SUB

Mutate x%
PRINT "after:"; x%   ' still 5; a temporary copy was passed
```

### `CONST` array parameter

```vb
SUB Show (CONST arr() AS INTEGER)
    PRINT arr(1)
    ' arr(1) = 0    ' error: cannot modify an element of a CONST array parameter
END SUB

DIM a(0 TO 2) AS INTEGER
a(1) = 123
Show a()
```

### `CONST` in a `DEF FN` parameter list

```vb
DEF FNInc (CONST x%) = x% + 1

PRINT FNInc(5)      ' 6
```

## Interaction with `DECLARE`

Forward declarations may also include `BYVAL`/`BYREF` and default values, and the definition must match:

```vb
DECLARE FUNCTION SumDefault (BYVAL n AS INTEGER, BYVAL m AS INTEGER = 7) AS INTEGER

FUNCTION SumDefault (BYVAL n AS INTEGER, BYVAL m AS INTEGER = 7) AS INTEGER
    SumDefault = n + m
END FUNCTION
```

## Current Boundary

- `BYVAL` and `BYREF` parameters may both have default expressions.
- `BYREF` arguments that are not plain, type-matching lvalues are passed through a temporary copy. The compiler warns for literals, expressions, default values, and type mismatches, but not for an intentionally parenthesized lvalue.
- Array parameters use empty parentheses `()` and cannot have default values.
- `CONST` parameters may not be assigned, `INPUT`/`READ`, `SWAP`ed, `REDIM`ed, `ERASE`d, or used as a `FOR` loop control variable.
- A `CONST` array parameter may not be passed to a non-`CONST` `BYREF` array parameter. A `CONST` scalar argument (a `CONST` parameter, a `CONST` variable, a literal, or any scalar expression) may be passed to a non-`CONST` `BYREF` scalar parameter; the compiler emits a temporary copy.

## Related Files / Tests

- `src/compiler/parser.hpp` (`ParseOneParam`, `ParseParamList`, `ParsePrimary`)
- `src/compiler/semantic_analyzer.hpp` (`IsByRefArgumentValid`, `IsByRefLvalue`, `TypesMatchForByRef`, `WarnByRefTemporary`)
- `src/compiler/code_generator.hpp` (`IsAssignableExpr`, `RequiresByRefTemp`, `BuildCallArg`)
- `tests/compile_tests/procedures/function_sub_extensions.bas`
- `tests/compile_tests/procedures/byref_default_allowed.bas`
- `tests/compile_tests/procedures/byref_literal_argument.bas`
- `tests/compile_tests/procedures/byref_implicit_literal_argument.bas`
- `tests/compile_tests/procedures/byref_implicit_variable_mutation.bas`
- `tests/compile_tests/procedures/byref_return_as_lvalue.bas`
- `tests/compile_tests/def_fn/def_fn_byref_param.bas`
- `tests/compile_tests/def_fn/def_fn_default_param.bas`
- `tests/compile_tests/def_fn/def_fn_byref_default_param.bas`
- `tests/compile_tests/def_fn/def_fn_array_param.bas`
- `tests/compile_tests/const/*.bas`
