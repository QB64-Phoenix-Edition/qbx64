# Infix Bitwise Shift and Rotate Operators

In QBX64, the standard bitwise shift and rotate operations (`_SHL`, `_SHR`, `_ROL`, `_ROR`) can be used as **infix binary operators** in addition to the traditional function call syntax (`_SHL(value, shift)`).

## Syntax

```basic
result = value _SHL shift_amount
result = value _SHR shift_amount
result = value _ROL shift_amount
result = value _ROR shift_amount
```

Both infix operator form and functional call form (`_SHL(val, n)`) are fully supported in expressions, constant expressions, and enum member initializers.

## Operator Precedence

To maintain intuitive mathematical evaluation and align with modern languages (such as C++), infix shift and rotate operators have the following precedence:

1. **Lower precedence than additive operators (`+`, `-`)**:
   `1 _SHL 2 + 3` evaluates as `1 _SHL (2 + 3)` = `32`.
2. **Higher precedence than relational operators (`=`, `<>`, `<`, `<=`, `>`, `>=`)**:
   `32 _SHR 2 > 5` evaluates as `(32 _SHR 2) > 5` = `8 > 5` (-1, True).

## Type Promotion and Constant Folding

- Like bitwise logical operators (`AND`, `OR`, `XOR`), shifting an operand promotes the evaluation to at least a 32-bit `LONG` (`int32_t`) integer.
- Unsigned operands are preserved and perform logical right shifts; signed operands perform arithmetic right shifts.
- Full compile-time constant folding is supported in `CONST` declarations and `_ENUM` member initializers.

## Related Tests

- `tests/compile_tests/core/shift_operators.bas`
- `tests/compile_tests/bitwise/rotations.bas`
- `tests/compile_tests/types/enum_underlying_types.bas`
