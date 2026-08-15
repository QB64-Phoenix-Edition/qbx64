# `value AS <type>` Numeric Cast

QBX64 supports an expression-level `value AS <type>` cast syntax as an alternative to the standard `_CAST` function. QB64-PE does not accept this syntax.

## QB64-PE Baseline

QB64-PE provides `_CAST` for explicit numeric casts:

```vb
DIM x AS LONG
x = _CAST(LONG, 300.5)
```

Using `AS <type>` at expression level is rejected:

```vb
x = 300.5 AS LONG    ' Name already in use (AS)
```

## QBX64-Extended Syntax

```vb
result = primary AS type
```

- The `AS <type>` clause is a postfix type-cast operator. It binds tighter than binary operators, so `x + y AS LONG` is parsed as `x + (y AS LONG)` and `x AS LONG + y` is parsed as `(x AS LONG) + y`.
- It behaves like `_CAST`: it performs a C-style `static_cast` to the requested numeric type without rounding or conversion functions.
- To cast a whole compound expression, wrap it in parentheses: `(x + y) AS LONG`.
- Supported target types are the numeric scalar types (`INTEGER`, `LONG`, `SINGLE`, `DOUBLE`, `_BYTE`, `_INTEGER64`, `_FLOAT`, `_OFFSET`, `_UNSIGNED ...`, `_BIT`).
- String casts are not supported; use `STR$` / `_TRIM$` / numeric-to-string helpers for that.

## Examples

```vb
DIM i AS INTEGER
i = 300.5 AS INTEGER
PRINT i     ' 300
```

This is especially useful in contexts where a nested expression must be forced to a specific width, for example inside `_MEMFILL`:

```vb
_MEMFILL mi, mi.OFFSET, mi.SIZE, 0 AS INTEGER
```

Equivalents using `_CAST`:

```vb
i = _CAST(INTEGER, 300.5)
_MEMFILL mi, mi.OFFSET, mi.SIZE, _CAST(INTEGER, 0)
```

Because `AS <type>` is postfix, it binds to the immediate operand. Use parentheses to cast a whole expression:

```vb
DIM a AS SINGLE, b AS SINGLE
a = 1.9
b = 1.1
PRINT a + b AS LONG     ' 2   (a + (b AS LONG))
PRINT (a + b) AS LONG   ' 3   (cast of a + b)
PRINT a AS LONG + b     ' 2.1 ((a AS LONG) + b)
```

## Current Boundary

- Only numeric target types are allowed. `123 AS STRING` produces a backend error because there is no direct numeric-to-string cast.
- `AS <type>` in this position is specifically recognized as a cast operator. It does not conflict with `NAME ... AS ...` or `DIM ... AS ...` because the parser only consumes it when the token after `AS` is a type keyword.
- The cast is postfix and binds tighter than binary operators. `-x AS LONG` is `-(x AS LONG)`, so `-1.5 AS _UNSIGNED INTEGER` evaluates to `-1`. Use `(-1.5) AS _UNSIGNED INTEGER` to cast the negative literal.

## Related Files / Tests

- `src/compiler/parser.hpp` (`ParsePostfix`, `IsCastTypeFollowing`)
- `src/compiler/semantic_analyzer.hpp`
- `src/compiler/code_generator.hpp`
- `tests/compile_tests/arrays/08_whole_member_array_memops_numeric.bas`
- `tests/compile_tests/types/as_type_cast_complex.bas`
