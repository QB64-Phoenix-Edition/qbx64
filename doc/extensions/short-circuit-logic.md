# _ANDALSO and _ORELSE

This page tracks current QBX64 support for QB64 short-circuit boolean operators.

## QB64-PE Topic Basis

- `_ANDALSO`
- `_ORELSE`

## Summary

`_ANDALSO` and `_ORELSE` provide short-circuit logical evaluation.

## Supported Forms

```vb
IF a <> 0 _ANDALSO b / a > 2 THEN
IF ready _ORELSE fallback THEN
```

## QBX64 Status

- Both operators are tokenized by the lexer.
- The parser recognizes them in expression parsing.
- Semantic analysis includes dedicated handling for these operators.
- Existing tests cover behavior where evaluation order matters.

## QBX64 Notes

- These operators are the preferred short-circuit boolean forms for QBX64/QB64-style code.
- They matter most when the right-hand side has side effects or would be invalid to evaluate eagerly.

## Related Tests

- `tests/compile_tests/operators_test/op_exp.bas`
- `tests/compile_tests/func_tostr/double.bas`
- `tests/compile_tests/func_tostr/float.bas`
- `tests/compile_tests/func_tostr/single.bas`
