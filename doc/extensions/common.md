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
- Top-level executable statements in secondary modules are omitted or executed during module initialization.

---

## 2. `COMMON` Blocks

### Syntax

```basic
COMMON [SHARED] [/blockname/] variable [AS type] [, ...]
```

- **Blank COMMON Block**: If `/blockname/` is omitted, variables belong to the default blank COMMON block.
- A named COMMON block groups variables under `/blockname/`. In linked QBX64 modules, storage is shared by matching block and variable names with compatible declarations. Microsoft BASIC matched variables by position and type within each block.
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

### C++ Lowering

COMMON block variables are lowered to C++ using inline global variables (`inline` linkage) within a dedicated namespace. This enables modern C++ linkers to coalesce matching COMMON symbols across translation units without multiple-definition errors or auxiliary linker scripts.

---

## Related Tests

- `tests/compile_tests/legacy/common_test.bas`
- `tests/compile_tests/legacy/common_shared_linked.bas`
