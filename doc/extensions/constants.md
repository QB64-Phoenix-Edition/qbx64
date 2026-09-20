# Constant Declarations and Pointer-Sized Offset Constants

QBX64 extends standard QuickBASIC and QB64-PE constant declarations with explicit type specifications (`CONST AS <type>`) and full support for `_OFFSET` and `_UNSIGNED _OFFSET` pointer-sized integer constants and constant expressions.

---

## 1. Explicit `CONST AS <type>` Typing

### QB64-PE Baseline

In QB64-PE:

- Constants determine their type through type suffixes (`%`, `&`, `!`, `#`, `$`, `%%`, etc.) attached to the constant name (e.g. `CONST MaxCount% = 100`).
- If no suffix is provided, the type is inferred from the literal or expression.
- QB64-PE rejects explicit `AS <type>` clauses in `CONST` declarations.

### Extended Syntax

```basic
CONST [AS <type>] <name> [AS <type>] = <valueExpr> [, ...]
```

- **Per-Constant `AS <type>`**: Explicitly specifies the type following the constant name:

  ```basic
  CONST x AS LONG = 5
  CONST y AS SINGLE = 3.14
  CONST name AS STRING = "QBX64"
  ```

- **Prefix `CONST AS <type>`**: When placed directly after `CONST`, the type applies to all subsequent comma-separated constants in that declaration list:

  ```basic
  CONST AS LONG a = 1, b = 2, c = 3
  CONST AS SINGLE pi = 3.14159, e = 2.71828
  ```

- **Precedence**: When both a type suffix and an explicit `AS <type>` clause are present, the explicit `AS <type>` takes precedence.
- **Allowed Types**: All scalar primitive types (integers, floats, offsets, bytes, strings) are supported. User-defined types and arrays are not allowed in `CONST` statements.

---

## 2. `_OFFSET` and `_UNSIGNED _OFFSET` Constants and Expressions

### QB64-PE Baseline

QB64-PE rejects `_OFFSET` and `_UNSIGNED _OFFSET` values in `CONST` declarations and reports a compile error for pointer-sized integer constants like `CONST foobar = 234%&`.

### Extended Syntax

QBX64 permits pointer-sized integer constants to be declared with `%&` and `~%&` suffixes or with explicit `AS _OFFSET` / `AS _UNSIGNED _OFFSET` clauses. These constants evaluate as compile-time values of type `intptr_t` and `uintptr_t` respectively:

```basic
' Suffix forms
CONST signedOffset = 123%&                    ' _OFFSET (intptr_t)
CONST unsignedOffset = 456~%&                 ' _UNSIGNED _OFFSET (uintptr_t)

' Explicit AS forms
CONST so AS _OFFSET = 123
CONST uo AS _UNSIGNED _OFFSET = 456

' Arithmetic and operations
PRINT signedOffset + 1
PRINT unsignedOffset * 2
```

- **Expression Promotion**: Pointer-sized values participate in compile-time constant folding and runtime expression promotion at the same rank as `_INTEGER64` / `_UNSIGNED _INTEGER64`.
- **C++ Lowering**: Emitted using `static_cast<intptr_t>(...)` or `static_cast<uintptr_t>(...)`.

---

## Related Tests

- `tests/compile_tests/const/typed_const_extension.bas`
- `tests/compile_tests/const/const_list_as_forms.bas`
- `tests/compile_tests/const/const_as_prefix.bas`
- `tests/compile_tests/const/offset.bas`
- `tests/compile_tests/types/offset_expressions.bas`
