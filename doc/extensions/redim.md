# REDIM

This page tracks current QBX64 support for `REDIM`, based on QB64-PE `REDIM` behavior.

## QB64-PE Topic Basis

- `REDIM`

## Summary

`REDIM` is used to dimension or resize dynamic arrays.

## Supported Form

```vb
REDIM arr(1 TO 5)
```

## QBX64 Status

- `REDIM` array bounds parsing is implemented.
- `REDIM` is represented through the shared `DIM/REDIM` AST path.
- The current parser treats `REDIM` as an array-dimensioning statement, not a scalar initializer form.

## QBX64 Notes

- Array initializer syntax with `REDIM` is intentionally rejected.
- Current parser error text for array initializer forms is `REDIM/DIM array initializer is not supported in parser yet`.

Rejected example:

```vb
REDIM arr(1 TO 5) = 0
```

## Related Tests

- `tests/compile_tests/arrays/redim_initializer.bas`
