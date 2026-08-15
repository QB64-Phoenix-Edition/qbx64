# `LEN` as a flexible `sizeof`

> **QBX64 extension.** QB64-PE already lets `LEN` return the byte size of a variable, array element, UDT instance, or UDT field. QBX64 extends this so `LEN` can also be used with type names directly, like C++ `sizeof`.

## QB64-PE baseline

In QB64-PE, `LEN` behaves as follows:

- `LEN(stringVar$)` returns the current number of characters in a variable-length string.
- `LEN(fixedString$)` returns the declared length of a fixed-length string (`STRING * n`).
- `LEN(numericVar)` returns the byte size of the variable's type (`LONG` = 4, `_INTEGER64` = 8, etc.).
- `LEN(array())` returns the total byte size of all array elements when called with empty parentheses.
- `LEN(array(index))` returns the byte size of one array element.
- `LEN(UDT_Name)` and `LEN(UDT_Name.field)` return the byte size of the UDT type or field.

The following form is rejected by QB64-PE and is also rejected by QBX64:

- `LEN(STRING)` — a variable-length string has no fixed size.

## QBX64-extended syntax

QBX64 allows `LEN` to take a type name directly, including fixed-length string type specifiers:

```vb
PRINT LEN(LONG)                 ' 4
PRINT LEN(_UNSIGNED LONG)       ' 4
PRINT LEN(_INTEGER64)           ' 8
PRINT LEN(_BYTE)                ' 1
PRINT LEN(SINGLE)               ' 4
PRINT LEN(DOUBLE)               ' 8
PRINT LEN(_OFFSET)              ' 8
PRINT LEN(_MEM)                 ' size of _MEM block descriptor
PRINT LEN(_BIT * 7)             ' 1 (7 bits rounded up to bytes)
PRINT LEN(_UNSIGNED _BIT * 9)   ' 2
PRINT LEN(STRING * 10)          ' 10 (fixed-length string type specifier)

TYPE MyType
    a AS INTEGER
    b AS LONG
    c AS STRING * 5
END TYPE

PRINT LEN(MyType)       ' 11
PRINT LEN(MyType.a)     ' 2
PRINT LEN(MyType.b)     ' 4
PRINT LEN(MyType.c)     ' 5
```

When the argument is a variable or expression, the existing behavior is preserved:

```vb
DIM x AS LONG
DIM s AS STRING * 10
DIM arr(1 TO 3) AS LONG
DIM u AS MyType

PRINT LEN(x)        ' 4
PRINT LEN(s)        ' 10
PRINT LEN(arr)      ' 3  (number of elements in the array variable)
PRINT LEN(arr())    ' 12 (total bytes of the array)
PRINT LEN(arr(1))   ' 4  (bytes per element)
PRINT LEN(u)        ' 11
PRINT LEN(u.b)      ' 4
```

## Notes

- `LEN(STRING)` (with no length) produces a compile-time error because a variable-length string has no fixed size. Use a string variable or field to obtain a length.
- `LEN(STRING * n)` is allowed and returns `n` bytes, since the fixed length is known at compile time.
- `_UNSIGNED` without a following type is rejected inside `LEN`.
- UDT member queries support single and nested static members (`LEN(Type.Level1.Level2.Field)`), but array element size queries (`LEN(Type.Arr(1).Field)`) are not supported as static type queries.

## Related Files / Tests

- `src/compiler/parser.hpp` (`ParseLenArgs`)
- `src/compiler/semantic_analyzer.hpp` (`AnalyzeCall` `BuiltinId::Len`, `TryResolveLenMemberType`)
- `src/compiler/code_generator.hpp` (`BasicTypeSizeExpr`)
- `tests/compile_tests/strings/len_extension.bas`
- `tests/compile_tests/strings/len_fixed_string_type.bas`
- `tests/compile_tests/strings/len_string_type_rejected.bas`
- `tests/compile_tests/strings/len_type_size_bytes.bas`
