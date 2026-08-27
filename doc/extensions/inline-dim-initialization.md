# DIM and Inline Initialization

This page documents QBX64's scalar inline initializer extension for `DIM`.

## QB64-PE Baseline

- `DIM` declares variables and arrays with optional `SHARED`, `AS <type>`, and suffixes.
- QB64-PE does **not** allow an `= <value>` initializer in a `DIM` statement.

## QBX64 Extension

QBX64 supports normal `DIM` declarations and also allows scalar variables to be initialized directly in the `DIM` statement.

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

Array initializers are fully supported using C++-style aggregate initialization blocks with `{ ... }`. This allows you to initialize both dynamic arrays, fixed arrays, and UDT arrays inline:

```vb
TYPE FOO
    s AS STRING
    a() AS INTEGER
END TYPE

' Initialize an array of UDTs containing dynamic strings and dynamic arrays
DIM foos(1) AS FOO = { {"Hello", {1, 2}}, {"World", {3, 4}} }

' Initialize a fixed 2D array
DIM arr(1, 1) AS INTEGER = { {1, 2}, {3, 4} }
```

Arrays without dimension bounds (dynamic by default) can also be assigned inline initializers, and they will be properly instantiated.

## Related Tests

- `tests/compile_tests/types/dim_initializer_forms.bas`
- `tests/compile_tests/types/primitive_matrix_compile.bas`
