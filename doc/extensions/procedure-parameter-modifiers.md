# Procedure Parameter Modifiers and Default Arguments

> **QBX64 extension.** `BYVAL`/`BYREF` parameter-mode keywords and default argument values are supported in user-defined `SUB`, `FUNCTION`, and `DEF FN` parameter lists. QB64-PE does **not** support `BYVAL` or `BYREF` inside user `SUB`/`FUNCTION` definitions, does not support `DEF FN` at all, and does not support default parameter values; in QB64-PE these modifiers are only allowed inside `DECLARE LIBRARY` blocks.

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
SUB | FUNCTION | DEF FN name ([BYVAL | BYREF] param [AS type] [= defaultExpr], ...)
```

- Parameters are `BYREF` by default (the caller's variable can be modified by the procedure).
- `BYVAL` makes a local copy; changes inside the procedure do not affect the caller.
- `BYVAL` parameters may have a default expression. Missing arguments at call sites are filled in from left to right.
- `BYREF` parameters may not have default values.
- `BYREF` arguments must be assignable expressions: variables, array elements, or member accesses. Literals and most function-return expressions are rejected.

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

### `BYREF` requires an assignable argument

```vb
SUB Touch (BYREF x AS INTEGER)
    x = x + 1
END SUB

DIM y AS INTEGER
y = 5
Touch y
PRINT y       ' 6

' Touch 5     ' error: BYREF argument must be assignable expression
```

### `BYREF` default is not allowed

```vb
SUB Bad (BYREF x AS INTEGER = 1)   ' error: BYREF parameter cannot have a default value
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

- Default values are only supported for `BYVAL` parameters.
- `BYREF` arguments are checked at compile time for lvalue-ness. This is stricter than QB64-PE, which synthesizes temporaries for literals passed to `BYREF` parameters inside `DECLARE LIBRARY`.
- Array parameters use empty parentheses `()` and cannot have default values.

## Related Files / Tests

- `src/compiler/parser.hpp` (`ParseOneParam`, `ParseParamList`)
- `src/compiler/semantic_analyzer.hpp` (`IsByRefArgumentValid`)
- `src/compiler/code_generator.hpp` (`emitParamSigAndArgs`)
- `tests/compile_tests/basic/function_sub_extensions.bas`
- `tests/compile_tests/basic/byref_default_not_allowed.bas`
- `tests/compile_tests/basic/byref_literal_argument.bas`
- `tests/compile_tests/basic/byref_implicit_literal_argument.bas`
- `tests/compile_tests/def_fn/def_fn_byref_param.bas`
- `tests/compile_tests/def_fn/def_fn_default_param.bas`
- `tests/compile_tests/def_fn/def_fn_byref_default_param.bas`
- `tests/compile_tests/def_fn/def_fn_array_param.bas`
