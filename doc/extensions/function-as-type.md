# `FUNCTION ... AS <type>` Return-Type Declarations

QBX64 allows the return type of a `FUNCTION` to be declared with an explicit `AS <type>` clause, the same way a variable or parameter is declared. QB64-PE only supports type suffixes (`%`, `&`, `!`, `#`, `$`, `%%`, etc.) for this purpose.

## QB64-PE Baseline

In QB64-PE a function's return type is determined solely by a type suffix attached to the function name:

```vb
FUNCTION AddNumbers& (a AS INTEGER, b AS INTEGER)
    AddNumbers& = a + b
END FUNCTION
```

QB64-PE rejects any form of `FUNCTION ... AS <type>`:

```vb
FUNCTION AddNumbers (a AS INTEGER, b AS INTEGER) AS LONG   ' Expected )
FUNCTION AddNumbers AS LONG                                ' Expected (
```

## QBX64-Extended Syntax

```vb
FUNCTION name [([parameters])] [BYREF | BYVAL] [AS type] [STATIC]
    name = returnValue
END FUNCTION
```

- The `AS <type>` clause may follow the parameter list (or the function name if there are no parameters).
- Supported `<type>` values include all scalar types and user-defined `TYPE`s.
- `BYVAL` is the default return mode and may be omitted.
- `BYREF` may be used before `AS <type>`. It causes the function result to be returned by reference to an internal static result slot. The value can be read normally; passing the function call as a `BYREF` argument or assigning to it behaves like a reference to that static slot.
- `STATIC` may still appear after the return type, just as it can after a suffixed function name.
- Parameters may use `BYVAL`/`BYREF` and default values; see [procedure-parameter-modifiers.md](procedure-parameter-modifiers.md).

## Examples

### Scalar `AS <type>`

```vb
FUNCTION AddNumbers (a AS INTEGER, b AS INTEGER) AS LONG
    AddNumbers = a + b
END FUNCTION
```

### UDT `AS <type>`

```vb
TYPE Pair
    a AS INTEGER
    b AS INTEGER
END TYPE

FUNCTION MakePair (BYVAL x AS INTEGER, BYVAL y AS INTEGER = 9) AS Pair STATIC
    DIM p AS Pair
    p.a = x
    p.b = y
    MakePair = p
END FUNCTION
```

### No parameters

```vb
FUNCTION MagicNumber AS LONG
    MagicNumber = 42
END FUNCTION
```

### `BYREF` return

```vb
FUNCTION RefStyle BYREF AS INTEGER
    RefStyle = 21
END FUNCTION
```

### `DECLARE FUNCTION ... AS <type>`

Procedural forward declarations also accept the `AS <type>` clause:

```vb
DECLARE FUNCTION AddNumbers (BYVAL a AS INTEGER, BYVAL b AS INTEGER) AS LONG
```

See [declare-procedure-handling.md](declare-procedure-handling.md) for full `DECLARE` syntax (`ALIAS`, `LIBRARY`, `CDECL`, etc.).

## Current Boundary

- Array return types are not supported.
- `FUNCTION ... AS STRING` works, but the idiomatic QB way to declare a string function is still the `$` suffix.
- `BYREF` return is implemented as a reference to the function's own static return slot, not as an alias to a caller variable.

## Related Files / Tests

- `src/compiler/parser.hpp` (`ParseFunction`)
- `src/compiler/semantic_analyzer.hpp`
- `src/compiler/code_generator.hpp` (`GenFunctionDef`)
- `tests/compile_tests/procedures/function_sub_extensions.bas`
