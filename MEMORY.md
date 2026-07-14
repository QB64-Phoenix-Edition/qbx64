# QBX64 Memory

Short-term context and actionable items for the QBX64 project. This file is updated whenever a major analysis or planning pass is done.

Last updated: 2026-07-15

## Current State

- The C++ compiler (`qbc`) and the runtime library (`libqbx64.a`) both build cleanly on Linux x86-64 with `make compiler` and `make runtime`.
- `src/compiler/` is a header-only C++20 pipeline: source reader, preprocessor, lexer, parser, semantic analyzer, code generator, and C API.
- The runtime in `lib/src/` is Raylib-based and already covers console output, basic graphics, math, strings, error codes, and a `DataStore` for `DATA`/`READ`/`RESTORE`.
- The BASIC IDE in `src/ide/` consumes the C API (`qbc_api.hpp` / `qbc_api.bi`) and supports compile-only (`-x`), formatter (`-y`), and syntax-check (`-k`) modes through `ide_cli.bi` and `ide_back.bi`.
- `make ide` is not yet working; compiling `src/qbx64.bas` with `qbc` fails with parser errors, primarily `DECLARE LIBRARY` and several BASIC constructs the compiler does not yet accept.
- The test suite is in `tests/`. `run_tests.sh` orchestrates `compile_tests`, `qbasic_tests`, and `formatter_tests`.
- `DESIGN.md` and `CONVENTIONS.md` now describe the current architecture and coding standards.

## Verified Working Commands

```bash
make runtime
make compiler
./qbc tests/compile_tests/basic/test.bas -o /tmp/test_out
./tests/assert.sh ./tests/compile_tests.sh ./qbc basic
```

## Low-Hanging Fruit (Short Term)

These are small, well-scoped items that can be addressed quickly and will have a high payoff in correctness, test signal, or IDE readiness.

### Compiler / IDE API

1. **`Compiler::CheckSyntax` is a stub.** It returns `ok = true` with an empty JSON array. Wire it to the real preprocessor + parser + semantic analyzer so the IDE gets actual diagnostics.
2. **`Compiler::Hover` and `Compiler::Complete` are stubs.** `Hover` and `Complete` return empty results. Implementing `Complete` is mostly scanning the token stream and symbol table for keywords and visible identifiers; `Hover` can return a symbol's type string.
3. **`Compiler::FormatSource` is a passthrough.** It currently returns the source unchanged. Implement the formatter over the AST in `formatter.hpp` or re-emit the source from the lexer.
4. **CLI `-k` does not syntax-check only.** `src/qbc.cpp` accepts `-k` but continues to compile. Skip code generation and native compilation when `-k` is present.
5. **CLI `-e` does not enforce `OPTION _EXPLICIT`.** `CompilerOptions` has `requireExplicitVariables` but it is not set from the `-e` switch.

### Parser / Language

1. **Parser rejects several easy statements.** Add parser support for:
   - `SWAP` (two variables / array elements)
   - `COMMON` (list of shared variables)
   - `DATA` / `READ` / `RESTORE` (DataStore is already implemented)
   - `ON ... GOSUB` (similar to `ON ... GOTO`)
   - `DIM` / `REDIM` array initializers (parser currently rejects `= { ... }`)
2. **Graphics statements are handled as opaque slurps.** `CIRCLE`, `PSET`, `PSET`, `PCOPY`, `PAINT`, `GET`, `PUT`, `DRAW`, `SOUND`, `SHELL`, `SLEEP`, `OPEN`, `CLOSE`, `FIELD`, `LOCK`, `UNLOCK`, `PALETTE`, `PEN`, `PLAY`, `WIDTH` are parsed as `OpaqueStmt` and dropped. The code generator already maps `CLS`, `LOCATE`, `_DISPLAY`, `CHDIR`, `MKDIR`, `RMDIR`, `NAME`, and `PRINT`/`SPC`/`TAB` so adding a `COLOR` mapping and similar is straightforward.
3. **Parser does not support `DECLARE LIBRARY`.** `src/compiler/qbc_api.bi` and `DECLARE LIBRARY` in user code fail. This is a blocker for compiling the IDE.
4. **IDE-compile issues with type suffixes and UDT parameters.** `src/ide/ide_tui.bi` and `src/ide/ide_dialog.bi` fail on `FUNCTION ...%%`, `SUB` with UDT parameters, and likely reserved words used as parameter names. Fix these incrementally after `DECLARE LIBRARY` is supported.

### Runtime

1. **`qbx_legacy.hpp` and `qbx_math.hpp` still have TODO stubs.** `qbx_math.hpp` has a TODO for error handling; `qbx_legacy.hpp` graphics stubs are mostly pass-throughs to `Graphics::`.
2. **`qbx_error.hpp` TODO: implement error handling.** The runtime error handling is currently a table of error numbers; the actual `SetError` / `GetError` / `OnError` flow is not wired.
3. **`Graphics` class is incomplete.** It has `Screen`, `NewImage`, `Cls`, `PSet`, `Line`, `Circle`, `Present`, `GetWidth`, `GetHeight`, `GetPixelSize`, and `RGB32`. It is missing `PALETTE`, `PAINT`, `PCOPY`, `PEN`, `PLAY`, `GET`, `PUT`, `DRAW`, `SLEEP`, `SOUND`, `SHELL`, `WIDTH`, and `COLOR`.
4. **`Console::Input` is declared but not implemented.** `INPUT` statements in user code will not work.

### Tests / Build

1. **Test `.err` files have stale line numbers.** Many `tests/compile_tests/basic/*.err` files expect line numbers like `271:1` or `274:1` while the compiler reports accurate source line numbers (`1:1`, `4:1`, etc.). Regenerate these expected files to match current output.
2. **`tests/compile_tests.sh` and `tests/qbasic_tests.sh` require `tests/assert.sh` to run.** `AGENTS.md` and `README.md` examples show them being invoked directly, which fails because `assert_success_named` is not defined. Update documentation or add the helper functions into the scripts.
3. **`byref_implicit_literal_argument` and `udt_fixed_array_function_sub` tests fail.** These reveal real compiler bugs: `BYREF` arguments should reject non-assignable expressions, and fixed UDT array handling in procedures needs a lower-bound fix.

## Medium-Term Targets

1. **Compile the IDE with `qbc`.** This is the milestone gate. `./qbc src/qbx64.bas -o qbx64` is currently the fastest way to find the next blocker.
2. **Port remaining `og/qbc/language/*.hh` snippets to `lib/src/`.** Priority order: strings, file I/O, math, console I/O, graphics.
3. **Salvage `og/qbc/lib/zopfli/` for `_DEFLATE` / `_INFLATE` support.**
4. **Implement remaining runtime builtins** (`func__base64encode`, `func__base64decode`, etc.).

## Reference Notes

- Gold behavior is authoritative; gold implementation quality is not.
- Use `og/qb64pe/internal/help`, the QB64-PE MCP, and `og/qb64pe/qb64pe -x -w` for semantics.
- Use `og/qbc/` as a design reference but rewrite cleanly.
- Keep `DESIGN.md` and `CONVENTIONS.md` updated when the architecture or conventions change.
