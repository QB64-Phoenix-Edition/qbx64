# Extended Types and Type Suffixes

QBX64 supports QB64-style extended primitive types and suffix-based default typing behavior.

## QB64-PE Topic Basis

- `Variable Types`
- `_UNSIGNED`
- `_OFFSET`
- `_BIT`

## Extended Type Keywords

Examples include:

- `_UNSIGNED`
- `_OFFSET`
- `_UNSIGNED _OFFSET`
- `_BIT`
- `_UNSIGNED _BIT`

These are tokenized and represented in the compiler type system.

## Type Suffix Support

The compiler handles classic and extended suffix patterns in symbol and constant resolution, including:

- `%`, `&`, `!`, `#`, `$`
- `%%`, `&&`
- `~%`, `~&`, `~%%`, `~&&`

## QBX64 Status

- These forms are tokenized and carried through semantic analysis.
- Suffix-aware symbol lookup is used in constant and variable resolution.
- Typed constant handling depends on this layer for correct width and signedness.

## Where This Matters

- Typed `CONST` declarations and lookups.
- Variable/symbol resolution where suffix and non-suffix forms must map correctly.
- Numeric literal typing and constant folding behavior.

## Practical Impact

This support preserves QB64-style source compatibility for typed identifiers and helps maintain correct signed/unsigned behavior in generated C++.

## Related Tests

- `tests/compile_tests/const/hex_literals.bas`
- `tests/compile_tests/cast/cast_test.bas`
- `tests/compile_tests/types/all_types.bas`
