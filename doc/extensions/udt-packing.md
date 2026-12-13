# `TYPE` packing with `_ALIGNED`, `_PACKED`, and `$ALIGN`

QBX64 lets you control the memory layout of user-defined types with `_ALIGNED` and `_PACKED` modifiers on the `TYPE ... END TYPE` declaration, and with the `$ALIGN` metacommand that sets the default layout for subsequent `TYPE` definitions.

## QB64-PE Baseline

QB64-PE user-defined types are **packed by default**: fields are laid out back-to-back with no padding, so the type size is exactly the sum of its field sizes. QBX64 preserves this behavior for unmodified `TYPE` declarations.

## QBX64-Extended Syntax

A `TYPE` declaration can have one packing modifier. Place it before `TYPE` or after the type name. Both placements select the same layout.

```vb
TYPE PackedType
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

TYPE AlignedType _ALIGNED
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

TYPE ExplicitPackedType _PACKED
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE
```

```vb
_ALIGNED TYPE AlignedPrefix
    tag AS _BYTE
    payload AS LONG
END TYPE

_PACKED TYPE PackedPrefix
    tag AS _BYTE
    payload AS LONG
END TYPE
```

- `_PACKED` places fields back-to-back. `LEN` returns the sum of their logical sizes.
- `_ALIGNED` uses the target C++ compiler's natural field alignment, including padding between fields and at the end of the record.

## `$ALIGN` Metacommand

`$ALIGN:ON` and `$ALIGN:OFF` set the default UDT layout for unqualified `TYPE` declarations that follow in the same source file. The initial default is packed. An explicit packing modifier in either position overrides the current `$ALIGN` state.

```vb
$ALIGN:OFF

TYPE PackedByDefault
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

$ALIGN:ON

TYPE AlignedByDefault
    a AS _BYTE
    b AS LONG
    c AS _BYTE
    d AS _INTEGER64
END TYPE

' Explicit modifiers still win:
TYPE StillPacked _PACKED
    a AS _BYTE
    b AS LONG
END TYPE

$ALIGN:OFF
```

`$ALIGN:ON` / `$ALIGN:OFF` also sets the `_ALIGN_` preprocessor flag to `TRUE` (`-1`) or `FALSE` (`0`) for use in `$IF` blocks. See [preprocessor defines](preprocessor-defines.md).

## Examples

```vb
PRINT LEN(PackedType)      ' 14  (1+4+1+8)
PRINT LEN(AlignedType)     ' 24  (1 + 3 pad + 4 + 1 + 7 pad + 8)
PRINT LEN(ExplicitPackedType) ' 14

DIM p AS PackedType
DIM a AS AlignedType
DIM m AS _MEM
m = _MEM(p)
PRINT m.SIZE                ' 14
m = _MEM(a)
PRINT m.SIZE                ' 24
```

Nested UDTs inherit the packing of their own declaration, not that of the parent:

```vb
TYPE Inner
    a AS _BYTE
    b AS LONG
END TYPE

TYPE AlignedInner _ALIGNED
    a AS _BYTE
    b AS LONG
END TYPE

TYPE PackedOuter
    i AS AlignedInner    ' 8 bytes (aligned)
    c AS _BYTE
END TYPE

TYPE AlignedOuter _ALIGNED
    i AS Inner           ' 5 bytes (packed)
    c AS _BYTE
END TYPE

PRINT LEN(PackedOuter)    ' 9
PRINT LEN(AlignedOuter) ' 6
```

## Notes

- A member reference can carry a suffix matching its declared type. For `slot AS LONG`, `item.slot&` refers to `item.slot`. For `tag AS STRING * 3`, `item.tag$` and `item.tag$3` use the same three-byte field. An explicit width must match the declaration.
- `_ALIGNED` and `_PACKED` are QBX64 extensions.
- `LEN` and `_MEM(...).SIZE` report the user-visible logical size. For packed types this equals the sum of field sizes; for aligned types it includes the alignment padding that the C++ compiler inserts.
- 1D fixed-size arrays with `lower > 0` preserve a leading `[0]` compatibility offset slot (excluded from logical `LEN` and `_MEM` spans), while multi-dimensional fixed-size arrays store their exact `upper - lower + 1` elements per dimension cleanly for contiguous packed struct layout.

## Related Files / Tests

- `src/compiler/ast.hpp` (`TypePacking` enum)
- `src/compiler/parser.hpp` (prefix and postfix packing modifiers)
- `src/compiler/formatter.hpp` (indentation and modifier placement)
- `src/compiler/preprocessor.hpp` (`$ALIGN:ON` / `$ALIGN:OFF` handling, `_ALIGN_` define)
- `src/compiler/semantic_analyzer.hpp` (UDT registration, `$ALIGN` default application)
- `src/compiler/code_generator.hpp` (`#pragma pack` emission, `BasicTypeSizeExpr`, `_MEM` size calculation)
- `src/compiler/type_system.hpp` (`UserTypeInfo`, `UserTypeField`)
- `tests/compile_tests/types/udt_packing.bas`
- `tests/compile_tests/types/udt_nested_packing.bas`
- `tests/compile_tests/types/udt_align_metacommand.bas`
