# Inline Variable, Array, and UDT Initialization

QBX64 extends the standard QB64 language by adding support for inline initialization on `DIM` declarations. Both scalar expressions (`= <expr>`) and C++ style brace aggregate initialization (`= { ... }`) for arrays and User Defined Types (UDTs) are supported at the point of declaration.

## QB64-PE Baseline

In standard QB64-PE:

- `DIM` declares variables and arrays with optional `SHARED`, `AS <type>`, and type suffixes.
- Initializers are **not** permitted in `DIM` statements; variables must be assigned in subsequent statements after declaration.
- Brace `{ ... }` aggregate initialization syntax is not supported.

## QBX64 Extension

QBX64 supports standard `DIM` declarations and allows both scalar variables, arrays (fixed and dynamic), and UDTs to be initialized directly in the `DIM` statement.

## Syntax

```basic
' Scalar initialization
DIM [SHARED] [AS <type>] <variable> [AS <type>] = <expr> [, ...]

' Array or UDT aggregate initialization
DIM [SHARED] <variable>(<bounds>) AS <type> = { <elements> }
DIM [SHARED] <variable> AS <udt_type> = { <field_values> }
```

## Supported Forms

### 1. Scalar Primitives and Strings

Scalar variables of all numeric types and strings (both variable-length and fixed-length) can be initialized inline. Multiple declarations on a single `DIM` line may each provide their own initializer:

```basic
DIM i AS INTEGER = 20
DIM AS LONG b = 100
DIM fname AS STRING = "screen.png"
DIM AS SINGLE x = 34.2, y = 45.5, z = 56.3
DIM s AS STRING = "Hello", n AS LONG = -45, c AS _BYTE = 32
DIM dflt = 77
DIM AS INTEGER p = -12, q = 7
DIM fixed AS STRING * 5 = "QB"
```

### 2. Fixed and Dynamic Arrays

Arrays of any type (including multi-dimensional, fixed, and dynamic arrays) can be initialized using nested brace lists `{ ... }`. Elements in the initializer list are assigned to the array starting at the lowest bound for each dimension (e.g., `LOWER TO UPPER`):

```basic
' 1D Fixed Array
DIM arr(1 TO 3) AS INTEGER = {10, 20, 30}
PRINT arr(1) ' Prints 10

' 2D Multi-dimensional Fixed Array
DIM matrix(1 TO 2, 1 TO 2) AS INTEGER = {{1, 2}, {3, 4}}
PRINT matrix(1, 1) ' Prints 1
PRINT matrix(2, 2) ' Prints 4

' Dynamic Array
$DYNAMIC
DIM dyn_arr(1 TO 2) AS INTEGER = {10, 20}
$STATIC
```

> **Note**: During semantic analysis, the compiler expands array initializer lists into logical element-by-element assignments. This guarantees that values correctly map to the array's explicit lower and upper bounds regardless of the internal C++ memory layout.

### 3. User Defined Types (UDTs)

User Defined Types can be directly initialized using nested initializer lists corresponding to their field order:

```basic
TYPE Vector2
    x AS SINGLE
    y AS SINGLE
END TYPE

TYPE Player
    Position AS Vector2
    Health AS INTEGER
END TYPE

' Initialize a simple UDT
DIM v AS Vector2 = {1.5!, 2.0!}

' Initialize a complex nested UDT
DIM p AS Player = {{10.0!, 20.0!}, 100}
```

### 4. Arrays of UDTs and UDTs Containing Arrays

Aggregates can be composed arbitrarily:

```basic
TYPE UDT_With_Array
    v AS Vector2
    arr(1 TO 2) AS INTEGER
END TYPE

' Array of UDTs
DIM points(1 TO 2) AS Vector2 = {{1.0!, 2.0!}, {3.0!, 4.0!}}

' UDT with an embedded array
DIM uwa AS UDT_With_Array = {{1.0!, 2.0!}, {10, 20}}
```

## Related Tests

- `tests/compile_tests/core/inline_init.bas`
- `tests/compile_tests/types/dim_initializer_forms.bas`
