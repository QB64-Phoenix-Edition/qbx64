# QBX64 Compiler — Agent Instructions

This file applies to the `src/compiler/` subsystem. It provides specific instructions for working on the header-only C++20 compiler pipeline.

---

## Architecture Overview

`src/compiler/` contains the **header-only C++20 compiler pipeline** (`*.hpp`) and standalone CLI driver (`src/compiler/qbc.cpp`, compiled to `qbc[.exe]` at the repo root). Write compiler build intermediates to `build/compiler/`.

| Stage | File | Responsibility |
| ----- | ---- | -------------- |
| Version | `version.hpp` | Single source of truth for version macros/constants (4.7.17) shared across C++ and `qbc.rc`. |
| Utilities | `util.hpp` | String/file helpers with no compiler dependencies. |
| Source | `source_location.hpp` / `source_reader.hpp` | Locations and source reading; tokenized/binary QB format decoding. |
| Lexer | `token.hpp` / `lexer.hpp` | Token types and hand-rolled lexer. |
| Preprocessor | `preprocessor.hpp` | `$IF`, `$INCLUDE`, `$LET`, metacommands, format detection. Search falls back to `inc/`. |
| Diagnostics | `diagnostics.hpp` | `Diagnostic` and `DiagnosticSink`. |
| AST | `ast.hpp` | `Expr`/`Stmt` hierarchy with `TypeRef` annotations. |
| Parser | `parser.hpp` | Recursive-descent parser. |
| Symbols | `symbol_table.hpp` | `SymbolTable`, `Symbol`, `Scope`. |
| Types | `type_system.hpp` | `TypeSystem`, `TypeInfo`, user types, default-type table. |
| Analysis | `semantic_analyzer.hpp` | Symbol resolution, type checking, constant folding, diagnostics. |
| Codegen | `code_generator.hpp` | Flush-left C++20 emission targeting `libqbx64.a`. |
| Format | `formatter.hpp` | BASIC pretty-printer. |
| Top-level | `compiler.hpp` | `Compiler` pipeline orchestration. |
| Driver | `qbc.cpp` | Standalone CLI driver compiling to `qbc[.exe]` in repo root. |
| Resources | `qbc.rc` | Windows icon (`src/qbx64.ico`) and `VERSIONINFO` resource script driven from `version.hpp`. |

---

## Type Mapping

| BASIC | C++ | Notes |
| ----- | --- | ----- |
| `INTEGER` / `%` | `int16_t` | |
| `LONG` / `&` | `int32_t` | |
| `_INTEGER64` / `&&` | `int64_t` | |
| `SINGLE` / `!` | `float` | Default numeric type. |
| `DOUBLE` / `#` | `double` | |
| `_FLOAT` | `long double` | 80-bit on x86, 128-bit on ARM64. |
| `STRING` / `$` | `QBX::DString` | Variable-length string. |
| `_BYTE` / `%%` | `int8_t` | |
| `_UNSIGNED ...` | `uintN_t` | Applies to byte, integer, long, integer64, offset. |
| `_OFFSET` | `intptr_t` | Pointers/handles use `_UNSIGNED _OFFSET` (`uintptr_t`). |
| `_BIT` | `QBX::SBit<N>` / `QBX::UBit<N>` | |
| `TYPE ... END TYPE` | Record layout and local type alias | Members use `mbr_<ordinal>`. |
| Arrays | `std::array` / `QBX::DArray<T>` | Fixed use `std::array`; dynamic use `QBX::DArray<T>`. |

---

## Emitted C++ Identifiers

- **Functions**: `FUNC_Name`
- **Subroutines**: `SUB_Name`
- **Types**: `TYPE_Name`
- **TYPE fields**: `mbr_<ordinal>` in a canonical record layout. Resolve BASIC member names through the type system.
- **ENUM members**: `val_MemberName`
- **Labels**: `LABEL_Name`
- **Variables**: `VAR_<CPPTYPE>_name` (e.g. `VAR_INT32_i`, `VAR_STRING_s`)

---

## Key Compiler Rules

1. **Strict Procedure Dichotomy on Builtins**:
   - Resolve user-procedure calls against definitions and declarations in the calling module, including forward definitions and `DECLARE LIBRARY` entries.
   - Treat a bare `Name:` at the start of a line as a label. With `-w`, suggest `CALL Name` if the name also resolves to a SUB callable without arguments.
   - Builtins returning values (e.g. `_glGetError`, `_gluNewQuadric`, `_gluProject`) are strictly **`FUNCTION`s**. Bare statement calls are rejected at compile time; use `CALL[S]` to discard the return value.
   - Plain `void` procedures are `SUB`s (`returnType == nullptr` in `Builtins`), callable bare or via `CALL[S]`, and uniformly rejected when used in function/expression positions without special-casing individual keywords.
   - Verify builtin signatures, argument counts, and semantics against `qb64pe-wiki` MCP, `doc/MS-BASIC/`, `doc/QB64-PE/`, and `../QB64pe/` before adding or changing compiler rules; do not invent arbitrary caps or extra arguments (e.g. `FREEFILE` takes 0 arguments).
2. **Reserved Keywords (No Exemptions)**:
   - All keywords and built-in names (`VAL`, `CLS`, `TIMER`, `POS`, `PRINT`, etc.) are strictly reserved words. Reject collision with `Identifier '<name>' is a reserved keyword`.
3. **AST Cloning for Global Thunks**:
   - `ON ERROR GOTO <label>` and `ON TIMER(n) GOSUB <label>` duplicate the main module AST in dispatch thunks (`QBC_GlobalErrorDispatch`) to prevent C++ stack corruption during unstructured jumps.
   - Procedure-scoped `ON LOCAL ERROR` uses local C++ `try...catch` unwinding.
   - Use `EventReturnException` for a labelled event return after the handler's own GOSUB frames are exhausted. The main module catches the transfer and dispatches to its label.
4. **Flush-Left Code Emission**:
   - Emitted `.cpp` files are intermediate native compiler artifacts. Emit flush-left (0 leading indentation) with `EmitLine()` dropping empty lines to minimize compilation overhead.
5. **BYREF Temporaries**:
   - When passing constants/literals/expressions to `BYREF` parameters, generate an lvalue temporary copy (e.g. `uint32_t __qbc_byref_tmp_N = ...;`).
   - Pass conditional values such as `_IIF` through a temporary. Check typed scalar call results with `TypeSystem::IsConvertible` when they initialize a temporary.
   - Preserve a function's `BYREF` return when wrapping a call that needs temporary arguments.
   - Resolve `_IIF` from the two value branches and emit each arm as a value of the resolved type. Check address operands for backing storage in semantic analysis.
6. **Diagnostics Style**:
   - Start with capital letter, sentence fragment, no trailing period.
   - Quote code names: `'MySub'`, `'INTEGER'`.
   - Update matching `.err` tests in `tests/compile_tests/` when modifying error diagnostics.
7. **Radix Literals**:
   - Resolve radix values and types in the parser. Use fixed-width signed interpretation for unsuffixed literals and honor an explicit integral suffix. Constant folding uses the interpreted value.
8. **Metacommand Comments**:
   - Recognize `$DYNAMIC`, `$INCLUDE`, and `$STATIC` in apostrophe and `REM` comments, and accept their bare forms. `$FORMAT:ON/OFF` is formatter-only and uses comment syntax; other non-legacy metacommands use bare syntax.
9. **Preprocessor Constants**:
   - Register compiler presets in `preproc_presets.hpp`. The evaluator and formatter share the registry, and aliases resolve to the same read-only value. Set Boolean presets through `SetBoolean` so true is `-1` and false is `0`. Keep public default values separate from metadata that records whether a directive was specified.
10. **Suffixed References**:
   - Match reference suffixes against the resolved storage type and store the declaration name for an alias in the AST. Retain the source spelling for exact array matches so diagnostics quote the original name. Use `MatchesReferenceSuffix` for string-family and exact-width checks. Resolve member aliases after identifying the object's `TYPE` so dotted names keep their own lookup rules.
   - Resolve `FOR` counters, named `NEXT` entries, and loop-body references with the same scalar lookup, including module storage visible to `DEF FN`. Assign grouped `NEXT` entries in nesting order and validate the symbols during semantic analysis. Emit the increment with the counter's value type so `BYREF` parameters update the caller's storage.
11. **COMMON scope**
    - Set the module symbol's visibility from `COMMON SHARED`, including declarations that reuse a preceding `DIM`. Re-enter the analyzed procedure scope during code generation so local storage and procedure `SHARED` aliases keep their resolved bindings.
    - Assign slot positions during semantic analysis in active declaration order. Generate each access through the resolved symbol's storage binding. Validate the same layout for source and precompiled modules.
    - Validate explicit block names with the standard user identifier rules and reject type suffixes. Omitted names use the empty block key.
12. **Compound comparisons**
    - Share comparison spelling rules through `MatchCompoundComparison`. Match spaces and tabs on one physical line and preserve the full source span for `DATA`. Apply canonical spellings only when formatting expressions with `AutoLayout`.
13. **Record sizes**
    - Emit one target-compiled logical size constant per user-defined type and reuse it through `BasicTypeSizeExpr`. Start from the target struct size and apply each field adjustment in a separate constant-evaluated statement. This preserves alignment padding and excludes compatibility slots from fixed array byte counts.
    - Parse the single explicit packing modifier in either position into `TypeDefStmt::packing`. Format both forms as `TYPE` blocks and preserve the modifier's placement.
14. **Optional statement operands**
    - Preserve empty positional slots for statements such as `CLS` when omission has its own runtime meaning. Use the builtin registry to check statement arity.
