# Inline Initialization

QBX64 extends the standard QB64 language by adding support for C++ style inline initialization using brace `{}` syntax.
This allows you to initialize variables, arrays, and User Defined Types (UDTs) at the exact moment they are declared with `DIM`.

## Syntax

```basic
DIM <variable> AS <Type> = <value_or_list>
```

## Supported Types

### 1. Primitives

You can initialize numeric and string variables inline.

```basic
DIM p AS INTEGER = 42
DIM text AS STRING = "Hello World"
```

### 2. Arrays

Arrays of any type (including multi-dimensional arrays, fixed arrays, and dynamic arrays) can be initialized.
The elements provided in the initializer list are assigned to the array starting at the array's lowest bound for each dimension (e.g., `LOWER TO UPPER`).

```basic
' 1D Array
DIM arr(1 TO 3) AS INTEGER = {10, 20, 30}
PRINT arr(1) ' Prints 10

' 2D Multi-dimensional Array
DIM matrix(1 TO 2, 1 TO 2) AS INTEGER = {{1, 2}, {3, 4}}
PRINT matrix(1, 1) ' Prints 1
PRINT matrix(2, 2) ' Prints 4
```

> **Note**: For arrays, QBX64 compiler converts the initializer list into a series of logical assignments during the semantic analysis phase. This ensures your values map correctly to the explicit bounds (such as `1 TO 3`) regardless of the internal C++ memory layout and the dummy `OPTION BASE 0` element.

### 3. User Defined Types (UDTs)

UDTs can be directly initialized using nested initializer lists.

```basic
TYPE Vector2
    x AS SINGLE
    y AS SINGLE
END TYPE

TYPE Player
    Position AS Vector2
    Health AS INTEGER
END TYPE

' Initialize a UDT directly
DIM v AS Vector2 = {1.5!, 2.0!}

' Initialize a complex nested UDT
DIM p AS Player = {{10.0!, 20.0!}, 100}
```

### 4. Arrays of UDTs

Combining both features allows initializing arrays of complex types.

```basic
DIM points(1 TO 2) AS Vector2 = {{1.0!, 2.0!}, {3.0!, 4.0!}}
```
