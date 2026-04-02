# DIM and Inline Initialization

This page tracks current QBX64 support for `DIM`, with emphasis on inline scalar initialization.

## QB64-PE Topic Basis

- `DIM`

## Summary

QBX64 supports normal `DIM` declarations and also supports initializing scalar variables directly in the declaration.

## Supported Forms

```vb
DIM i AS INTEGER = 20
DIM AS LONG b = 100
DIM fname AS STRING = "screen.png"
DIM AS SINGLE x = 34.2, y = 45.5, z = 56.3
DIM s AS STRING = "Hello", n AS LONG = -45, c AS _BYTE = 32
DIM dflt = 77
DIM AS INTEGER p = -12, q = 7
DIM fixed AS STRING * 5 = "QB"
```

## Notes

- Scalar `DIM` initializers are parsed and code-generated.
- Multiple declarations on one `DIM` line can each have their own initializer.
- Fixed-length string initialization is supported.
- `REDIM` follows array-redimensioning behavior and is not intended as a scalar initializer form.

## QBX64-Specific Notes

- The inline initializer form is treated as a supported QBX64 language feature and is exercised by compile tests.
- The alternative `DIM AS <type> name` form is also supported.

## Current Limitation

Array initializer syntax in `DIM`/`REDIM` is currently not supported by the parser.

Example that is rejected:

```vb
DIM arr(1 TO 5) = 0
```

## Related Tests

- `tests/compile_tests/types/dim_initializer_forms.bas`
- `tests/compile_tests/types/primitive_matrix_compile.bas`
