# QBX64 Array Extensions

QBX64 extends QB64-PE array handling with explicit dynamic/static allocation modes, resizable array declarations, and a runtime `QBX::ArrayView<T>` binding for open-array parameters.

## QB64-PE Baseline

In QB64-PE:

- `DIM` creates fixed arrays by default; `REDIM` can create or resize dynamic arrays.
- `REDIM _PRESERVE` resizes an array while keeping existing elements, but it can only change the upper bound of the last dimension.
- `$DYNAMIC` and `$STATIC` metacommands change the default array allocation mode.
- Array parameters are passed by reference and use an open-array syntax `arr()`.

A matching type suffix can be used when referring to an array declared with
`AS`. After `DIM samples(2 TO 4) AS INTEGER`, `samples%(3)`, `LBOUND(samples%)`,
and `samples%()` as a procedure argument use the declared array and its bounds.
For `DIM tags(2 TO 4) AS STRING * 3`, both `tags$(3)` and `tags$3(3)` use
the three-byte element.

## QBX64-Extended Syntax

### `$DYNAMIC` and `$STATIC` defaults

```vb
$DYNAMIC
DIM A(9) AS LONG            ' resizable / dynamic by default

$STATIC
DIM B(9) AS LONG            ' fixed-size array
```

### `_DYNAMIC` and `_STATIC` array qualifiers (Prefix and Postfix)

QBX64 supports both **prefix** and **postfix** syntax for explicit array sizing qualifiers (`_DYNAMIC` and `_STATIC`), matching QB64-PE syntax across `TYPE` definitions, `DIM`, `STATIC`, and `COMMON` declarations:

```vb
' Postfix syntax (placed after array bounds, before AS type):
DIM A(9) _DYNAMIC AS LONG       ' explicitly dynamic array
DIM B(9) _STATIC AS LONG        ' explicitly fixed array

' Prefix syntax (placed before the array name):
DIM _DYNAMIC C(9) AS LONG       ' explicitly dynamic array
DIM _STATIC D(9) AS LONG        ' explicitly fixed array

' Inside user-defined types (TYPE ... END TYPE):
TYPE T
    Values() _DYNAMIC AS LONG   ' resizable UDT field (postfix)
    _DYNAMIC DynValues(9) AS SINGLE ' resizable UDT field (prefix)
    Fixed(9) _STATIC AS LONG    ' fixed-size UDT field (postfix)
    _STATIC StaticValues(9) AS SINGLE ' fixed-size UDT field (prefix)
    AS DOUBLE _DYNAMIC F1(5), _STATIC F2(5) ' AS-list prefix
END TYPE

' Statement-level defaults and combinations:
DIM SHARED _DYNAMIC S1(9) AS LONG   ' SHARED before _DYNAMIC
DIM _DYNAMIC SHARED S2(9) AS LONG   ' _DYNAMIC before SHARED

' Multi-variable declarations with per-declarator modifiers:
DIM _DYNAMIC X(9) AS LONG, _STATIC Y(9) AS LONG
DIM AS SINGLE _DYNAMIC M1(5), _STATIC M2(5)
```

- Empty parentheses `()` create a resizable dynamic array.
- `_STATIC` with empty parentheses is rejected (`_STATIC arrays must specify explicit bounds`).
- Conflicting qualifiers on the same array (`_DYNAMIC _STATIC`) are rejected at compile time.
- UDT array fields respect the active `$DYNAMIC`/`$STATIC` default and any explicit modifier.

### Dynamic array runtime: `QBX::DArray<T>`

Dynamic arrays are implemented with `QBX::DArray<T>`, which stores per-dimension lower and upper bounds and supports non-zero lower bounds. This replaces the earlier `std::vector`-based implementation and the `__lb_*`/`__sz_*` companion variables.

```vb
DIM A(-5 TO 5) _DYNAMIC AS LONG
A(-5) = 1
A(0) = 2
A(5) = 3
PRINT LBOUND(A); UBOUND(A)
```

### Open-array parameters: `QBX::ArrayView<T>`

Array parameters are passed as `QBX::ArrayView<T>&` (or `QBX::ArrayView<const T>&` for `CONST` arrays). The view carries the array's bounds, so a `SUB` or `FUNCTION` can receive any matching array without copying it.

```vb
SUB Show (A() AS LONG)
    FOR I = LBOUND(A) TO UBOUND(A)
        PRINT A(I)
    NEXT
END SUB

DIM B(2) AS LONG
B(0) = 10: B(1) = 20: B(2) = 30
CALL Show(B())
```

- Array parameters cannot be `BYVAL`.
- Fixed array arguments must have a lower bound of `0` when passed to external `DECLARE LIBRARY` routines.
- `CONST` arrays can be passed to `CONST` array parameters; a non-`CONST` `BYREF` array parameter rejects a `CONST` array argument.

### `REDIM _PRESERVE` and `REDIM _RETAIN`

```vb
DIM A(2) _DYNAMIC AS LONG
REDIM _PRESERVE A(4) AS LONG    ' grow last dimension, keep values
REDIM _RETAIN A(1 TO 4) AS LONG ' change any bounds, keep values
```

- `_PRESERVE` can only change the upper bound of the last dimension. It cannot change the number of dimensions or the bounds of earlier dimensions.
- `_RETAIN` can change the bounds of any existing dimension but cannot change the number of dimensions.

### `ERASE`

`ERASE` clears a dynamic array (deallocating its storage) or reinitializes a fixed array. Deep member `ERASE` is supported for array fields inside user-defined types.

```vb
DIM A() _DYNAMIC AS LONG
REDIM A(9) AS LONG
ERASE A
```

## Examples

### Mixed fixed and dynamic arrays

```vb
$STATIC
DIM Fixed(0 TO 9) AS LONG

$DYNAMIC
DIM Dyn() AS LONG
REDIM Dyn(0 TO 9) AS LONG

FOR I = 0 TO 9
    Fixed(I) = I
    Dyn(I) = I * 10
NEXT

FOR I = 0 TO 9
    PRINT Fixed(I); Dyn(I)
NEXT
```

### UDT with resizable field

```vb
TYPE Buffer
    Data() _DYNAMIC AS _BYTE
END TYPE

DIM B AS Buffer
REDIM B.Data(1023) AS _BYTE
B.Data(0) = 65
B.Data(1023) = 90
```

### Array parameter with view

```vb
SUB Sum (A() AS LONG, Total AS LONG)
    Total = 0
    FOR I = LBOUND(A) TO UBOUND(A)
        Total = Total + A(I)
    NEXT
END SUB

DIM Values(1 TO 3) AS LONG
Values(1) = 10
Values(2) = 20
Values(3) = 30
DIM Result AS LONG
CALL Sum(Values(), Result)
PRINT Result   ' 60
```

## Current Boundary

- `_RETAIN` is a QBX64 keyword but is not documented in QB64-PE; it is provided for compatibility with the earlier QBX runtime behavior.
- Array return types from `FUNCTION`s are not supported.
- Brace initializer syntax (`{ ... }`) is supported for fixed and dynamic `DIM` arrays as well as `REDIM` arrays; see [inline-initialization.md](inline-initialization.md).

## Related Files / Tests

- `src/runtime/array/qbx_array.hpp` / `src/runtime/array/qbx_array_check.cpp` (`QBX::ArrayView`, `QBX::DArray`)
- `src/compiler/semantic_analyzer.hpp` (`AnalyzeDim`, array-mode handling)
- `src/compiler/code_generator.hpp` (`GenArrayViewExpr`, `DArrayInitExpr`, array parameter emission)
- `tests/compile_tests/arrays/`
  - `arrays_fixed_mixed.bas`
  - `arrays_mixed_fixed_dynamic.bas`
  - `array_view_params.bas`
  - `dynamic_static_qualifiers.bas`
  - `err_dynamic_static_conflict.bas`
  - `Retain_Preserve.bas`
  - `retain_test.bas`
  - `redim_initializer.bas`
  - `08_whole_member_array_memops_numeric.bas`
