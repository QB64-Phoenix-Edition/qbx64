# _NEGATE

This page tracks current QBX64 support for `_NEGATE`, based on QB64-PE `_NEGATE` behavior.

## QB64-PE Topic Basis

- `_NEGATE`

## Summary

`_NEGATE` is a logical negation operator:

- `0` becomes `-1` (true)
- any non-zero value becomes `0` (false)

This is different from `NOT`, which performs bitwise inversion.

## Supported Form

```vb
result = _NEGATE value
```

## QBX64 Status

- `_NEGATE` is tokenized and parsed as a unary operator.
- Semantic analysis supports `_NEGATE` in normal expressions.
- Compile-time `CONST` evaluation supports `_NEGATE`.
- Code generation lowers `_NEGATE` with QB64 truth-value semantics (`-1/0`).

## Related Tests

- `tests/compile_tests/operators_test/op_exp.bas`
- `tests/compile_tests/const/negate.bas`
