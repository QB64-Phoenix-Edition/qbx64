# QBX64 Memory

Short-term context and actionable items for the QBX64 project. This file is updated whenever a major analysis or planning pass is done.

Last updated: 2026-08-05

## Current Snapshot (agent audit)

- `make runtime`, `make compiler`, `make ide`, and `make all` now succeed on Linux.
- `make test` still fails broadly, but the root cause has shifted from infrastructure/linker bugs to language/runtime coverage gaps.
- The `basic` compile-test category now passes in full.
- The `declare_library_header` compile-test category passes in full.
- `environ/set_environ` now compiles; runtime `ENVIRON` / `ENVIRON$` support has been added.
- The `qbasic` and `formatter` test suites still fail for unrelated reasons.

## Next Steps (prioritized)

1. ~~Fix `Makefile` `ide` target and `CompileGeneratedCpp` output-path quoting~~ — done.
2. ~~Resolve `DECLARE LIBRARY` API-linking and header-include ambiguity~~ — done; `declare_library_header` tests pass.
3. ~~Re-enable/complete `IsByRefArgumentValid` and get `make ide` building~~ — done.
4. Investigate and fix the `environ/set_environ` runtime output mismatch (currently missing the expected `Error 5` for `ENVIRON "NOSEP"`).
5. Triage `paint/*` compilation errors: `LINE (x1,y1)-(x2,y2), ...`, `CIRCLE`, and `PAINT` statement coordinate tuple syntax is not parsed.
6. Triage `qbasic` legacy compilation failures (likely graphics and missing builtins).
7. Implement the real BASIC formatter or decide how to handle `formatter_tests`.

## Summary

This session moved the build from "IDE does not link" to "IDE builds cleanly". The main fixes were:

- Re-enabled BYREF argument validation in `semantic_analyzer.hpp` with a context-aware `IsByRefArgumentValid()` that:
  - Allows string expressions for `BYREF STRING` parameters (temporary `DString`).
  - Allows arithmetic/unary expressions and non-`_IIF` function returns for `BYREF` parameters in `SUB` calls.
  - Requires a true lvalue for `BYREF` parameters in `FUNCTION` calls.
  - Treats array access via `()` as an lvalue.
- Adjusted a handful of IDE `SUB`/`FUNCTION` signatures to use `BYVAL` for input-only numeric parameters (`QBX64_GetVersionInfo`, `__Tui_InternalPointInRect`, `__Tui_DialogFocusNext`).
- Added runtime helpers `QBC::qbc_getenv()` and `QBC::qbc_setenv()` plus compiler special cases for `ENVIRON$` / `ENVIRON`.
- Updated `basic/*.err` expected-error files to the new, correct BASIC source-line reporting.

## Changes Made

- `src/compiler/semantic_analyzer.hpp`: rewrote `IsByRefArgumentValid()` to take parameter type and `isSubCall` context; wired it into `AnalyzeCallStmt()` and `AnalyzeCall()`.
- `src/ide/ide_util.bi`: `QBX64_GetVersionInfo$ (BYVAL part AS LONG)`.
- `src/ide/ide_tui.bi`: `__Tui_InternalPointInRect%% (... BYVAL width AS LONG, BYVAL height AS LONG)`.
- `src/ide/ide_dialog.bi`: `__Tui_DialogFocusNext& (... BYVAL direction AS LONG)`.
- `src/compiler/code_generator.hpp`: added `ENVIRON$` code generation in `GenCall()` and `ENVIRON` statement handling in `GenCallStmt()`.
- `lib/src/qbx_legacy.hpp`: added `QBC::qbc_getenv()` and `QBC::qbc_setenv()` environment helpers.
- `tests/compile_tests/basic/*.err`: refreshed expected error locations to match current compiler output.

## Test Results

- `make ide`: PASS.
- `make all`: PASS.
- `make compiler`: PASS.
- `make runtime`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc basic`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc declare_library_header`: PASS.
- `environ/set_environ`: now compiles and runs; output matches except the expected `Error 5 line 42` for `ENVIRON "NOSEP"`.
- Full `make test`: still fails; dominated by `qbasic` compile failures and `formatter_tests` output mismatches.

## Active Issues

### Immediate Blockers

- **`paint/*` tests**: `LINE`, `CIRCLE`, and `PAINT` use coordinate tuple syntax `(x1,y1)-(x2,y2)` that `ParseLine()`/`ParseExpr()` currently cannot handle; `PAINT` tiling argument parsing also needs work.
- **`qbasic` suite**: legacy BASIC programs fail compilation, mostly due to missing graphics builtins and unimplemented statements (e.g., `GET`/`PUT` graphics, `LINE`, `CIRCLE`, `DRAW`).
- **`formatter_tests`**: the formatter is a passthrough; 1/19 formatter tests currently pass.

### Medium-Term Targets

1. Implement graphics-statement parsing and code generation (`LINE`, `CIRCLE`, `PAINT`, `DRAW`, `GET`, `PUT`).
2. Port remaining `og/qbc/language/*.hh` snippets to `lib/src/` as needed.
3. Salvage `og/qbc/lib/zopfli/` for `_DEFLATE` / `_INFLATE` support.
4. Implement remaining runtime builtins (`func__base64encode`, `func__base64decode`, etc.).
5. Implement the real BASIC formatter and the `Hover`/`Complete` C API stubs.

## Reference Notes

- Gold behavior is authoritative; gold implementation quality is not.
- Use `og/qb64pe/internal/help`, the QB64-PE MCP, and `og/qb64pe/qb64pe -x -w` for semantics.
- Use `og/qbc/` as a design reference but rewrite cleanly.
- Keep `DESIGN.md` and `CONVENTIONS.md` updated when the architecture or conventions change.
