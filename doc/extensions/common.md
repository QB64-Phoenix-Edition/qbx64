# COMMON Variables and Multi-Translation-Unit (Multi-TU) Compilation

QBX64 supports multi-source compilation across independent translation units and Microsoft PDS 7.1 / QuickBASIC 4.5 style `COMMON` variable blocks.

---

## 1. Multi-Translation-Unit (Multi-TU) Compilation

### QB64-PE Baseline

In QB64-PE, programs must be structured as a single main source file, relying on `$INCLUDE` directives to pull in supporting code. Passing multiple source files to the compiler command line is not supported.

### QBX64 Extension

The `qbc` compiler driver accepts multiple `.bas` source files in a single invocation:

```bash
./qbc main.bas helper1.bas helper2.bas -o myprogram
```

- The first file listed (`main.bas`) is treated as the primary entry module and generates the program's `qbx_main` entry point.
- Secondary modules (`helper1.bas`, `helper2.bas`) are compiled as companion translation units: their procedures and `COMMON` variables are compiled into separate object files and linked together into the final executable.
- Secondary modules supply declarations and procedures. Dimension dynamic `COMMON` arrays in the main program or in a procedure.

---

## 2. `COMMON` Blocks

### Syntax

```basic
COMMON [SHARED] [/blockname/] variable [AS type] [, ...]
```

- **Blank COMMON Block**: If `/blockname/` is omitted, variables belong to the default blank COMMON block.
- A named COMMON block groups variables under a case-insensitive `/blockname/`. The first declaration in one module shares storage with the first declaration of that block in another module. The same rule applies to every subsequent position. Variable names are local to each module.
- Block names follow QBX64's identifier rules and cannot carry type suffixes. Keywords, built-in names, and names with a single leading underscore are reserved. `__BLANK` and `___BLANK` identify distinct named blocks. [Identifier rules](identifier-length.md)
- Successive declarations append to their block in source order after conditional compilation and `$INCLUDE` expansion. Modules can declare different lengths when the slots in their shared prefix are compatible.
- `COMMON SHARED` makes the declared variables visible to procedures in the same module. A procedure can opt into a plain `COMMON` variable with its own `SHARED` statement.

### Supported Forms

```basic
' Blank common block
COMMON x AS INTEGER, y AS LONG

' Named common block
COMMON /PlayerData/ Health AS INTEGER, Score AS LONG

' Shared common block
COMMON SHARED /EngineData/ FrameRate AS SINGLE, DeltaTime AS SINGLE
```

### Sharing a layout

These declarations share one `LONG` and one `STRING`, in that order.

```basic
' main.bas
COMMON SHARED /Results/ countValue AS LONG, statusText AS STRING

' reader.bm
COMMON SHARED /Results/ total AS LONG, messageText AS STRING
```

Including the same `.bi` file in each module is a convenient way to keep larger layouts in sync.

Matching slots must have compatible BASIC types. This includes string length, array storage class and element type, and record fields and packing. Fixed arrays with the same element count can use different local bounds and shapes. Their shared elements are stored in QuickBASIC order, with the first subscript varying fastest. Dynamic arrays share their allocation and bounds, so a `DIM` or `REDIM` performed by one module is visible in the others. Declare a fixed array with a preceding constant-bound `DIM`. The historical `COMMON arrayName(rank)` form declares a dynamic array.

When QBX64 can see both declarations, an incompatible slot is a compiler error with both source locations. If modules come from separately compiled objects or archives, their layouts are also validated at startup before BASIC code runs.

### Migrating from name-based linkage

Arrange declarations in a common order in each participating module and rebuild every BASIC object or archive in the program. Objects from older versions use the previous linkage and lack the layout descriptors required to validate a mixed build. The generated C++ representation of BASIC records also uses field layouts to give equivalent record definitions the same storage type.

QBX64's `CHAIN` handoff transfers entries in declaration order and supports named blocks across executables. Linked-module validation applies to the modules that form each executable.

---

## Related Tests

- `tests/compile_tests/legacy/common_test.bas`
- `tests/compile_tests/legacy/common_shared_linked.bas`
- `tests/compile_tests/legacy/common_positional_linked.bas`
