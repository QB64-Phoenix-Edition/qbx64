# _IIF

This page tracks current QBX64 support for `_IIF`, based on QB64-PE `_IIF` behavior.

## QB64-PE Topic Basis

- `_IIF`

## Summary

`_IIF(condition, truePart, falsePart)` is an inline conditional expression.

## Supported Form

```vb
result = _IIF(x > 0, x, y)
label$ = _IIF(age >= 18, "adult", "minor")
```

## QBX64 Status

- `_IIF` is recognized during semantic analysis.
- The resulting expression type is inferred from the second and third arguments.
- Code generation lowers `_IIF` to a C++ conditional expression.

## QBX64 Notes

- The current code generator emits `_IIF` as `condition ? truePart : falsePart`.
- This gives branch-selective evaluation at code generation time.
- Mixed-type branches rely on compiler result-type inference before lowering.
- String and numeric cases are both covered in tests.

## Related Tests

- `tests/compile_tests/iif/iif_test.bas`
- `tests/compile_tests/http/read_example.bas`
