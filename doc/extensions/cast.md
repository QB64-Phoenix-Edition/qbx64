# _CAST

This page tracks current QBX64 support for `_CAST`, based on QB64-PE `_CAST` behavior.

## QB64-PE Topic Basis

- `_CAST`

## Summary

`_CAST` performs an explicit numeric conversion to a requested target type.

## Supported Form

```vb
value = _CAST(LONG, x)
value = _CAST(_UNSIGNED _BYTE, x)
value = _CAST(_OFFSET, x)
```

## QBX64 Status

- `_CAST` is represented in the AST as `CastExpr`.
- Semantic analysis injects and tracks typed cast expressions.
- Code generation lowers `_CAST` directly to C++ `static_cast<...>(...)`.

## Supported Target Types

- `SINGLE`
- `DOUBLE`
- `_FLOAT`
- `_BYTE`
- `INTEGER`
- `LONG`
- `_INTEGER64`
- `_OFFSET`
- `_UNSIGNED` applied to integer-family targets

## QBX64 Notes

- `_CAST` is for numeric conversion, not string conversion.
- Signed and unsigned width behavior follows the compiler type system and generated C++ casts.
- The test suite exercises `_CAST` across literals, variables, UDT fields, arrays, and mixed-width integer types.

## Related Tests

- `tests/compile_tests/cast/cast_test.bas`
