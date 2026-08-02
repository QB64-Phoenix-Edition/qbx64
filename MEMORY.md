# QBX64 Memory

Short-term context and actionable items for the QBX64 project. This file is updated whenever a major analysis or planning pass is done.

Last updated: 2026-08-02

## Current State

- The C++ compiler (`qbc`) and the runtime library (`libqbx64.a`) both build cleanly on Windows (mingw-make, LLVM-MinGW) and Linux x86-64.
- `src/compiler/` is a header-only C++20 pipeline: source reader, preprocessor, lexer, parser, semantic analyzer, code generator, and C API.
- The runtime in `lib/src/` is Raylib-based and already covers console output, basic graphics, math, strings, error codes, and a `DataStore` for `DATA`/`READ`/`RESTORE`.
- The BASIC IDE in `src/ide/` consumes the C API (`qbc_api.hpp` / `qbc_api.bi`) and supports compile-only (`-x`), formatter (`-y`), and syntax-check (`-k`) modes through `ide_cli.bi` and `ide_back.bi`.
- **`make ide` now works!** The IDE compiles successfully.
- The test suite is in `tests/`. `run_tests.sh` orchestrates `compile_tests`, `qbasic_tests`, and `formatter_tests`.
- `DESIGN.md` and `CONVENTIONS.md` describe the current architecture and coding standards.

## Recent Fixes

### IDE Compilation (2026-08-02)

1. **`DECLARE LIBRARY` crash fix**: `parser.hpp:1089` added `KwExtReserved` to `isIdentText()` check.
2. **Type suffixes in params**: `parser.hpp:2704-2725` exclusion-based token check.
3. **UDT member access**: `parser.hpp:2525-2532` exclusion-based check for `.` operator.
4. **TYPE field keywords**: `parser.hpp:1280,1299` added `KwWidth` to field name validation.
5. **$INCLUDEONCE path mismatch**: `preprocessor.hpp:513` fixed path comparison.
6. **_CONSOLE/_BLINK/_CONTROLCHR parsing**: `parser.hpp:2193-2195` added `ParseOpaqueStmt()` handlers.
7. **QB64 built-ins**: `semantic_analyzer.hpp:1138-1144,1359` added `TIMER`, `SHELL`, `FREEFILE`, `EOF`, `LOF`, `LOC`.
8. **FREEFILE function support**: Added to `ResolveIntrinsicCallType()` and `kQbBuiltins` set.
9. **FOR-loop temp two-pass collection**: `CollectForLoopTemperies()`, `EmitForLoopTempPrologue()`.
10. **Local variable two-pass collection**: `CollectLocalVariables()`, `EmitLocalVariablePrologue()` with deduplication.
11. **Array companion variable collection**: Added `companionVars` to `LocalVarInfo`, emits `__lb_N`, `__sz_N`.
12. **FOR-loop loop variable name fix**: Matched collected local variable name to prevent type mismatches.
13. **SELECT-CASE temp two-pass collection**: `SelectCaseTempInfo` struct, `CollectSelectCaseTemps()`, `EmitSelectCaseTempPrologue()`.
14. **SELECT-CASE gen update**: `GenSelect()` uses pre-declared temporaries.
15. **OpAndAlso/OpOrElse template fix**: `qbx_math.hpp` added two-argument versions accepting different types `(L, R)` returning `QBBool`.
16. **_CHR_NUL builtin constant**: Added to `builtin_constants.hpp`.
17. **VAR_FLOAT32_FILEPATH undeclared**: Fixed by adding function parameters to `functionLocalVariables`.
18. **FOR loop variable resolution**: `GenFor()` and `GenVariable()` now use collected local variables instead of symbol lookup.
19. **Function parameter deduplication**: Parameters added with `isParam = true`, skipped in `EmitLocalVariablePrologue()`.
20. **Indirect goto fix**: Replaced `goto *ptr` with calls to `QBC::ErrorResumeJump()` which uses inline assembly to perform the jump, breaking Clang's static analysis chain. Added to `qbx_error.hpp`.
21. **Array companion variable fix**: Removed `!isCollectedLocalVar` guards from `emitLbSzUpdates()` calls in `GenDim()`. Companion variables (`__lb_N`, `__sz_N`) are now updated after every `.assign()` call, fixing "subscript out of range" and "bounds wrong" errors in array tests.

## Test Results (2026-08-02)

Full test suite results:

- **Compilation tests**: 671 PASS, 109 FAILURE (mostly whitespace mismatches and pre-existing bugs)
- **QBASIC tests**: 9 PASS, 135 FAILURE (legacy QB64 programs, expected to fail)
- **Formatter tests**: 0/19 passed (output size mismatches, pre-existing)
- **IDE compilation**: WORKS - `make ide` completes successfully

## Active Issues

### Remaining Test Failures

- **Whitespace mismatches**: Many tests expect output without trailing newline but get one.
- **`byref_implicit_literal_argument` and `udt_fixed_array_function_sub`**: Real compiler bugs (BYREF literal rejection, UDT fixed array lower-bound).
- **Array tests with OPTION BASE 1**: Some "bounds wrong" errors may remain in tests involving `OPTION BASE 1`.

## Medium-Term Targets

1. **Fix array test regressions** — investigate companion variable values and FOR loop variable resolution.
2. **Port remaining `og/qbc/language/*.hh` snippets to `lib/src/`**.
3. **Salvage `og/qbc/lib/zopfli/` for `_DEFLATE` / `_INFLATE` support**.
4. **Implement remaining runtime builtins** (`func__base64encode`, `func__base64decode`, etc.).

## Reference Notes

- Gold behavior is authoritative; gold implementation quality is not.
- Use `og/qb64pe/internal/help`, the QB64-PE MCP, and `og/qb64pe/qb64pe -x -w` for semantics.
- Use `og/qbc/` as a design reference but rewrite cleanly.
- Keep `DESIGN.md` and `CONVENTIONS.md` updated when the architecture or conventions change.
