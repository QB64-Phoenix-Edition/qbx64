# Bitwise Shift and Rotate Operators

In QBX64, the standard QB64-PE bitwise shift and rotate functions (`_SHL`, `_SHR`, `_ROL`, `_ROR`) have been extended so they can also be used natively as **infix binary operators**.

## Syntax

```basic
result = value _SHL shift_amount
result = value _SHR shift_amount
result = value _ROL shift_amount
result = value _ROR shift_amount
```

You can still use the traditional function call syntax (e.g., `_SHL(value, shift_amount)`). Both are fully supported.

## Precedence

To maintain predictable execution for developers accustomed to modern programming languages, the precedence of these operators exactly mirrors **C++ shift operators**:

1. **Lower precedence than addition/subtraction:** `+` and `-` will evaluate *before* the shift.
   *Example:* `1 _SHL 2 + 3` evaluates as `1 _SHL (2 + 3)`, resulting in `32`.
2. **Higher precedence than relational operators:** `<, >, =, <=, >=, <>` will evaluate *after* the shift.
   *Example:* `32 _SHR 2 > 5` evaluates as `(32 _SHR 2) > 5`, which is `8 > 5` (True).

## Type Promotion

Consistent with QB64's logical operators (`AND`, `OR`, `XOR`), using shift/rotate operations as infix operators will automatically promote the operands to at least a 32-bit `LONG` (`int32_t`) type during evaluation.

```basic
DIM b AS _BYTE
b = 1
PRINT b _SHL 2 ' Promoted and evaluates to 4 (LONG)
```
