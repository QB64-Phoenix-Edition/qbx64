# `_ENUM .. END _ENUM` Enumerated Types

This page documents QBX64's `_ENUM .. END _ENUM` language extension, which provides structured, scoped enumerated types with automatic numbering, optional underlying integer storage sizing, and qualified member access.

## QB64-PE Baseline

- QB64-PE has no native `ENUM` or `_ENUM` keyword or enumerated type construct.
- Constants must be declared individually using separate `CONST` statements.
- Grouping related values typically requires prefixing constant names manually (e.g. `COLOR_RED`, `COLOR_BLUE`), which pollutes the module namespace and risks naming collisions.

## QBX64 Extension

QBX64 introduces `_ENUM <name> [AS <numeric_type>] .. END _ENUM` as a modern, type-safe language extension:

1. **Exclusively Qualified Access (`EnumName.Member`)**: Members are always accessed through their enclosing enum name (e.g. `Colors.Red`). Unqualified or bare member access (`Red`) does not resolve to the enum member, preventing namespace pollution and avoiding collisions across different enums.
2. **Mandatory Unique Enum Identifier**: Every enum must have a name, which must be unique across the translation unit (TU). It cannot collide with user-defined types (`TYPE`) or other enums.
3. **Underlying Numeric Storage**: The underlying integer type can be specified with `AS <numeric_type>`, supporting `_BYTE`, `INTEGER`, `LONG`, `_INTEGER64`, `_OFFSET`, and their `_UNSIGNED` variants. If omitted, the underlying type defaults to `LONG` (32-bit signed integer).
4. **Auto-Incrementing Values**: Members auto-increment by 1 from the previous member's value (starting at 0 for the first member if not explicitly assigned). Explicit values can be assigned via `= <constexpr>`, resetting the auto-increment counter for subsequent members.
5. **Compile-Time Constant Initializers**: Explicit member values can use compile-time constant expressions, including literals, arithmetic operators, bitwise operators, and earlier members of the same or previously defined enums.
6. **Implicit Integer Compatibility**: Enum values and variables (`DIM x AS EnumName`) are freely interchangeable with integer expressions (arithmetic, bitwise operations, array indices, parameter passing, and `SELECT CASE`).
7. **Block Terminator**: The construct is strictly terminated with `END _ENUM` (two separate tokens).

---

## Syntax & Examples

### Basic Declaration & Auto-Increment

```basic
_ENUM Colors
    Black              ' 0
    Blue               ' 1
    Green              ' 2
    Cyan               ' 3
    Red = 10           ' Explicit value: 10
    Magenta            ' 11
    Yellow             ' 12
    White              ' 13
END _ENUM
```

Members can also be declared on a single line separated by commas or colons:

```basic
_ENUM Alignment
    Left, Center, Right
END _ENUM

_ENUM Directions: North: South: East: West: END _ENUM
```

### Specifying Underlying Numeric Type

```basic
_ENUM SmallFlags AS _BYTE
    Negative = -10
    Zero = 0
    Positive = 50
END _ENUM

_ENUM LargeFlags AS _INTEGER64
    Low = 1
    High = 4294967296
    Max = 9000000000
END _ENUM

_ENUM UnsignedFlags AS _UNSIGNED LONG
    MinVal = 0
    MidVal = 2147483648
    MaxVal = 4294967295
END _ENUM
```

### Member References in Other Constants & Enums

Members of an enum can be referenced in subsequent member initializers or in other enums using qualified access:

```basic
_ENUM PowersOfTwo
    Bit0 = 1
    Bit1 = PowersOfTwo.Bit0 * 2    ' 2
    Bit2 = PowersOfTwo.Bit1 * 2    ' 4
    Bit3 = PowersOfTwo.Bit2 * 2    ' 8
END _ENUM
```

### Interoperability with `CONST`

Enum member initializers can reference existing `CONST` definitions, and `CONST` statements can reference enum members:

```basic
CONST BASE_OFFSET = 100
CONST STEP_VAL = 5

_ENUM Config
    First = BASE_OFFSET                    ' Initialized from CONST (100)
    Second = Config.First + STEP_VAL       ' Expression with enum member and CONST (105)
    Third                                  ' Auto-incremented (106)
END _ENUM

CONST DERIVED_VAL = Config.Third * 2       ' CONST initialized from enum member (212)
```

### Variable Declaration & Usage

Enum types can be used to type variables, array elements, and procedure parameters:

```basic
DIM c AS Colors
c = Colors.Red
PRINT c                ' Prints 10

' Free numeric compatibility
c = c + 5
IF c = 15 THEN PRINT "Arithmetic works"

' Constant array bounds
DIM counts(Colors.Black TO Colors.White) AS LONG
counts(Colors.Green) = 42

' SELECT CASE
SELECT CASE c
    CASE Colors.Red
        PRINT "Red"
    CASE Colors.Magenta
        PRINT "Magenta"
    CASE ELSE
        PRINT "Other"
END SELECT

' Procedure parameters
SUB SetColor (newColor AS Colors)
    PRINT "Setting color to"; newColor
END SUB

SetColor Colors.Cyan
```

---

## C++ Lowering & Codegen Architecture

The QBX64 compiler lowers `_ENUM` constructs to C++20 as follows:

1. **Type & Namespace Declaration (`emitTypes`)**:
   For an enum defined as `_ENUM Colors AS LONG`, the code generator emits a type alias and an enclosing namespace:

   ```cpp
   using TYPE_COLORS = int32_t;
   namespace ENUM_COLORS {
       constexpr int32_t Black = static_cast<int32_t>(0LL);
       constexpr int32_t Blue = static_cast<int32_t>(1LL);
       constexpr int32_t Green = static_cast<int32_t>(2LL);
       constexpr int32_t Cyan = static_cast<int32_t>(3LL);
       constexpr int32_t Red = static_cast<int32_t>(10LL);
       constexpr int32_t Magenta = static_cast<int32_t>(11LL);
       constexpr int32_t Yellow = static_cast<int32_t>(12LL);
       constexpr int32_t White = static_cast<int32_t>(13LL);
   }
   ```

2. **Qualified Member Access (`GenMember`)**:
   Every qualified access such as `Colors.Red` (or case variations like `colors.red`) is lowered to:

   ```cpp
   ENUM_COLORS::Red
   ```

   Because QBX64 uses the canonical casing from the AST registration, access remains fully case-insensitive in BASIC while matching the exact C++ symbol.
3. **Variable Lowering**:
   A variable `DIM c AS Colors` is typed with underlying rank `int32_t` and mangled as:

   ```cpp
   int32_t VAR_INT32_C{};
   ```

   Assigning `c = Colors.Red` emits:

   ```cpp
   VAR_INT32_C = ENUM_COLORS::Red;
   ```

4. **Procedure Calling & BYREF Temporaries**:
   Because enum members are compile-time constants (`constexpr`), passing `Colors.Red` to a non-const `BYREF` parameter causes the compiler (`RequiresByRefTemp`) to automatically create an ephemeral temporary variable (`__qbc_byref_tmp_...`), identical to passing literal numbers.
5. **Zero Runtime Overhead**:
   Because `TYPE_<EnumName>` is directly aliased to the underlying scalar integer type (`int8_t`, `int16_t`, `int32_t`, `int64_t`, or their unsigned variants), arithmetic operations, comparisons, array indexing, and `SELECT CASE` expressions generate direct machine instructions with zero conversion penalty.

---

## Compile-Time Error Conditions

- **Bare Unqualified Member Access**: Accessing `Red` instead of `Colors.Red` does not resolve to the enum member (causes an undeclared variable error under `OPTION _EXPLICIT`).
- **Assignment to Enum Constant**: Attempting to assign a value to an enum member (e.g. `Colors.Red = 5`) is rejected as an invalid assignment to a non-assignable expression.
- **Duplicate Enum Name**: Defining an `_ENUM` whose name is already used by an existing `_ENUM` or `TYPE` in the same translation unit produces `Duplicate definition of enum '<name>'`.
- **Non-Integer Underlying Type**: Declaring `_ENUM Foo AS SINGLE` or `_ENUM Foo AS STRING` produces `Enum underlying type must be an integer type`.
- **Type Suffix on Member**: Suffixes like `Red%` or `Red&` produce `Enum member cannot have a type suffix`.
- **Unknown Member**: Referencing `Colors.NonExistent` produces `Unknown member '<member>' in enum '<name>'`.

---

## Related Tests

- `tests/compile_tests/types/enum_basic.bas`
- `tests/compile_tests/types/enum_underlying_types.bas`
- `tests/compile_tests/types/enum_const_init.bas`
- `tests/compile_tests/types/err_enum_bare_access.bas`
- `tests/compile_tests/types/err_enum_duplicate.bas`
- `tests/compile_tests/types/err_enum_assign_constant.bas`
- `tests/compile_tests/types/err_enum_non_integer.bas`
- `tests/compile_tests/types/err_enum_member_suffix.bas`
- `tests/compile_tests/types/err_enum_unknown_member.bas`
