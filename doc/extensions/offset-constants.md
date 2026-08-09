# `_OFFSET` and `_UNSIGNED _OFFSET` Constants and Expressions

This page documents QBX64's extension that allows `_OFFSET` and `_UNSIGNED _OFFSET` values in `CONST` declarations and in runtime expressions.

## QB64-PE Baseline

- QB64-PE rejects `_OFFSET` and `_UNSIGNED _OFFSET` values in `CONST` expressions.
- The `const/offset` test in the QB64-PE suite expects a compile-time error for `CONST foobar = 234%&`.

## QBX64 Extension

QBX64 allows pointer-sized integer constants to be declared with the `%&` and `~%&` suffixes (or the explicit `AS _OFFSET` / `AS _UNSIGNED _OFFSET` forms). These constants are treated as compile-time values of type `intptr_t` and `uintptr_t` respectively and may be used in any context where an integer constant is valid.

## Supported Forms

```vb
CONST signedOffset = 123%&                    ' _OFFSET
CONST unsignedOffset = 456~%&                 ' _UNSIGNED _OFFSET

CONST so AS _OFFSET = 123
CONST uo AS _UNSIGNED _OFFSET = 456

PRINT signedOffset
PRINT unsignedOffset
PRINT signedOffset + 1
```

## Notes

- The value is stored as a pointer-sized signed or unsigned integer and emitted as `static_cast<intptr_t>(...)` or `static_cast<uintptr_t>(...)` in the generated C++.
- Arithmetic, comparison, and bitwise operators work on `_OFFSET` / `_UNSIGNED _OFFSET` literals and variables the same way they do on `_INTEGER64` / `_UNSIGNED _INTEGER64` values.
- Pointer-sized values participate in expression type promotion at the same rank as `_INTEGER64` / `_UNSIGNED _INTEGER64`.
- This is a QBX64-specific deviation from QB64-PE; code that must remain portable to QB64-PE should avoid `_OFFSET` constants and `_OFFSET` expressions beyond simple pointer values.

## Current Limitation

The constant expression must be compile-time foldable (literals, other constants, and intrinsic constant functions), as with all `CONST` values.

## Related Tests

- `tests/compile_tests/const/offset.bas`
- `tests/compile_tests/types/offset_expressions.bas`
