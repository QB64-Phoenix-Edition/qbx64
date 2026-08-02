# QBX64 Memory

Short-term context and actionable items for the QBX64 project. This file is updated whenever a major analysis or planning pass is done.

Last updated: 2026-08-02

## Current State

- The C++ compiler (`qbc`) and the runtime library (`libqbx64.a`) both build cleanly on Windows (mingw-make, LLVM-MinGW) and Linux x86-64.
- `src/compiler/` is a header-only C++20 pipeline: source reader, preprocessor, lexer, parser, semantic analyzer, code generator, and C API.
- The runtime in `lib/src/` is Raylib-based and already covers console output, basic graphics, math, strings, error codes, and a `DataStore` for `DATA`/`READ`/`RESTORE`.
- The BASIC IDE in `src/ide/` consumes the C API (`qbc_api.hpp` / `qbc_api.bi`) and supports compile-only (`-x`), formatter (`-y`), and syntax-check (`-k`) modes through `ide_cli.bi` and `ide_back.bi`.
- `make ide` is not yet working; compiling `src/qbx64.bas` with `qbc` fails with parser errors, primarily `DECLARE LIBRARY` and several BASIC constructs the compiler does not yet accept.
- The test suite is in `tests/`. `run_tests.sh` orchestrates `compile_tests`, `qbasic_tests`, and `formatter_tests`.
- `DESIGN.md` and `CONVENTIONS.md` describe the current architecture and coding standards.

## Recent Fixes

- **CLI flags wired**: `-e` (OPTION _EXPLICIT), `-k` (syntax-check-only), `-y` (format), `-x` (compile-only), `-z0`/`-z1` (warning level).
- **`Compiler::CheckSyntax` wired** to full preprocessor + parser + semantic analyzer pipeline, returning real JSON diagnostics.
- **`Compiler::FormatSource` stub** implemented (currently passthrough).
- **`#line` directive escaping** fixed: backslashes converted to forward slashes.
- **`escapePathForShell` helper** added to quote paths with spaces for shell commands.
- **`TypeRef::TypeName()`** added for BASIC type names (INTEGER, LONG, STRING, etc.).
- **FOR loop code generation** fixed: native C++ `for(;;)` loop replaces manual labels + while, fixing jump-bypasses-initialization errors in most cases.
- **Two-pass FOR-loop temps** (2026-08-02): Clang's indirect-goto static analysis considers all possible targets of any indirect-goto pointer in a function. Since `__qbc_error_next_target` is assigned to labels both before and after FOR-loop temporaries, clang flagged every indirect-goto as jumping past init. Fix: two-pass code gen collects all FOR-loop temps first, emits them at function scope before any labels, then generates normal code that re-uses pre-emitted temps.
- **Compiler rejects several easy statements.** Add parser support for:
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
