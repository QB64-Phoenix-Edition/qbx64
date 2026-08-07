# CONST `AS <type>` Typing

This page documents QBX64's extension that lets `CONST` declarations explicitly declare a type with `AS <type>`.

## QB64-PE Baseline

- QB64-PE `CONST` can use type suffixes (`%`, `&`, `!`, `#`, `$`, etc.) on the constant name.
- The type can also be inferred from the value.
- QB64-PE does **not** support an `AS <type>` clause in a `CONST` statement.

## QBX64 Extension

QBX64 supports the standard suffix/inferred forms and additionally allows `AS <type>` after the constant name (or after `CONST` for a shared type across a comma-separated list).

## Supported Forms

```vb
CONST x AS LONG = 5
CONST y AS SINGLE = 3.14
CONST name AS STRING = "QBX64"

CONST AS LONG a = 1, b = 2, c = 3
CONST AS SINGLE pi = 3.14159, e = 2.71828

CONST n& = 100                          ' suffix form still works
CONST AS _INTEGER64 big = 9223372036854775807
```

## Notes

- `AS <type>` can appear once after `CONST` to apply to every name in a comma-separated list, or after each individual name.
- When both a suffix and `AS <type>` are present, the explicit `AS <type>` takes precedence.
- Only primitive types are allowed; user-defined types and arrays are rejected.
- Constants are still compile-time values; the type is used to evaluate and cast the constant expression and to generate the correct C++ type in the output.

## Current Limitation

The value expression must be constant-foldable at compile time (literals, other constants, and intrinsic constant functions). This is the same limitation as standard `CONST`.

## Related Tests

- `tests/compile_tests/const/typed_const_extension.bas`
- `tests/compile_tests/const/const_list_as_forms.bas`
- `tests/compile_tests/const/const_as_prefix.bas`
