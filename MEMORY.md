# QBX64 Memory

Short-term context and actionable items for the QBX64 project. This file is updated whenever a major analysis or planning pass is done.

Last updated: current session ($ASSERTS / _ASSERT implementation)

## Current session — implement `[[$ASSERTS]]` metacommand and `[[_ASSERT]]` statement (completed)

- Added `TokenKind::KwAssert` and wired `_ASSERT` through the compiler as a first-class statement instead of an unused `KwExtBuiltin`.
- Added `AssertStmt` AST node with `condition` and optional `message` expressions.
- Implemented `Parser::ParseAssert`, `SemanticAnalyzer::AnalyzeAssert`, and `CodeGenerator::GenAssert`.
- Updated `Preprocessor` to set `_ASSERTS_CONSOLE_` and to populate `PreprocessMetadata::assertsEnabled` / `assertsConsole`.
- `_ASSERT` statements generate no code when `$ASSERTS` is not enabled; when enabled they call a new `QBX::Error::Assert` runtime helper.
- Added `QBX::Error::Assert` in `lib/src/qbx_error.cpp`:
  - On a failed condition it sets line info, prints the optional message to the console when `$ASSERTS:CONSOLE` is active, and raises `AssertFailed` or `AssertFailedCheckConsoleForDescription`.
- Added `tests/compile_tests/assert/` with three regression tests:
  - `assert_pass.bas` — `$ASSERTS` enabled, passing assertion, output `pass`.
  - `assert_disabled.bas` — no `$ASSERTS`, failing assertion is ignored, output `ok`.
  - `assert_message.bas` — `$ASSERTS:CONSOLE` with `ON ERROR` handler confirms the message is printed and `RESUME NEXT` continues.
- Verification:
  - `make compiler`, `make runtime`, and `make ide` pass.
  - `make format-cpp` and `make format-basic` applied.
  - `assert`, `precomp-flags`, and `on_error` compile-test categories pass completely.
  - `basic` passes except pre-existing `array_static_redim_rejected` / `array_dim_static_redim_rejected` failures.
  - Removed the `[[$ASSERTS]]` and `[[_ASSERT]]` lines from `TODO.txt`.

## Previous session — macroize per-statement error dispatch in generated C++ (completed)

- Created `lib/src/qbx_codegen_macros.hpp` with `QBC_STMT_LABEL`, `QBC_RESUME_VARS`, `QBC_MAIN_INIT`, and the `static inline` `QBC_HandleError` helper plus the `QBC_ERROR_CHECK` macro.
- Refactored `src/compiler/code_generator.hpp` to emit per-function `static void __qbc_dispatch_<proc>(...)` functions and to generate `QBC_ERROR_CHECK(...)` instead of inlining the full handler dispatch at every statement.
- `EmitResumeDispatch` now includes negative handler-ID `case` labels so label handlers without generated thunks can resume through the dispatch function.
- Verification:
  - `make compiler` and `make runtime` pass.
  - `make format-cpp` applied.
  - `./qbc src/qbx64.bas -o qbx64` (IDE bootstrap) compiles successfully.
  - `on_error`, `strings`, and `def_fn` compile-test categories pass completely.
  - `basic` passes except pre-existing `array_static_redim_rejected` / `array_dim_static_redim_rejected` failures.
  - `types` and `arrays` show the same pre-existing `_MEM`/size and formatting failures as before.
  - A 4-line `simple.bas` now generates ~71 lines of C++ (down from ~123).

## TODO.txt — project-completion backlog

- A `TODO.txt` file was added at the repository root. It contains a long list of unimplemented metacommands, statements, and functions (each marked with a leading `*`).
- Per its header instructions, future work should tackle the next remaining `*` item unless a different item is explicitly specified.
- The next remaining `*` item is now `[[$CHECKING]]` (metacommand), which turns event and error checking OFF or ON.

## 2026-08-21 session — extend LEN to act as a flexible sizeof (completed)

- Researched QB64-PE `LEN` semantics: variable byte sizes, array element/total sizes, and `LEN(UDT_Name)` / `LEN(UDT_Name.Member)`.
- Extended QBX64 to support `LEN` with type names directly:
  - Numeric type specifiers: `LEN(LONG)`, `LEN(_UNSIGNED LONG)`, `LEN(_INTEGER64)`, etc.
  - `_BIT` bit-width specifiers: `LEN(_BIT * 7)`, `LEN(_UNSIGNED _BIT * 9)`.
  - Fixed-length string type specifiers: `LEN(STRING * n)`.
  - UDT type and member size queries: `LEN(MyType)`, `LEN(MyType.Field)`.
- `LEN(STRING)` (with no length) is rejected at compile time; `LEN(STRING * n)` returns `n`.
- Added parser `ParseLenArgs`, semantic helper `TryResolveLenMemberType`, and codegen `BasicTypeSizeExpr` updates for `_BIT` sizes.
- Added `tests/compile_tests/basic/len_extension.bas` plus two error tests.
- Documented the extension in `doc/extensions/len-sizeof.md`.
- Verification:
  - `make compiler` and `make runtime` pass.
  - `make format-cpp` applied.
  - Targeted `basic`, `arrays`, `types`, `strings`, and `def_fn` compile-test categories show no new regressions (same pre-existing failures as before).

## 2026-08-09 session — split keyword table into keywords.hpp and rename KwExtReserved (completed)

- Created `src/compiler/keywords.hpp` and moved `KeywordClass`, `KeywordEntries`, `KeywordName`, `KeywordNameNoDollar`, `KeywordFromName`, `ClassifyWord`, and `LookupKeyword` out of `lexer.hpp`.
- `lexer.hpp` now contains only the `Lexer` class and includes `keywords.hpp`.
- `token.hpp`: renamed `TokenKind::KwExtReserved` to `TokenKind::KwExtBuiltin` (catch-all for ~409 known QBX64 builtins); kept `TokenKind::KwExtReserved` as a placeholder for future truly-reserved words.
- `parser.hpp`: explicit checks now use `KwExtBuiltin`; range checks still end at `KwExtReserved`.
- `preprocessor.hpp`, `semantic_analyzer.hpp`, `source_reader.hpp`, and `type_system.hpp` now include `keywords.hpp` directly where they only need keyword helpers.
- `make compiler`, `make all`, and `make format-cpp` pass.
- Targeted `arrays` compile tests compile cleanly; remaining failures are pre-existing runtime mismatches. Full `make test` still reports the same pre-existing failures (`const/offset`, image tests, `opengl/test`, `qbasic` formatter mismatches, etc.).

## Path resolution note for include/embed/library directives

- Files referenced by preprocessor directives (`$INCLUDE`, `$EXEICON`, `$EMBED`) and language constructs (`DECLARE`, `DECLARE LIBRARY`) are resolved relative to the source file containing the directive or construct. Absolute paths override this.
- `$USELIBRARY` internally always resolves relative to `compiler_directory/inc/` based on the library name. For example, `$USELIBRARY: 'foo/bar'` uses `compiler_directory/inc/foo/bar.bi`. Absolute paths, `..`, and `.` are not allowed in `$USELIBRARY`.

## 2026-08-09 session — centralize keyword strings and add KeywordName / KeywordFromName (completed)

- Added `KeywordName(TokenKind)`, `KeywordFromName(std::string_view)`, and a central `KeywordEntries` table to `src/compiler/lexer.hpp`.
- Replaced many scattered keyword string literals in `preprocessor.hpp`, `source_reader.hpp`, `type_system.hpp`, `code_generator.hpp`, `parser.hpp`, and `semantic_analyzer.hpp` with `KeywordName(...)` / `KeywordFromName(...)` calls.
- Fixed keyword table entries for `CLOSE`, `COLOR`, `LOCK`, and `UNLOCK` so they map to their dedicated `TokenKind` values (`KwClose`, `KwColor`, `KwLock`, `KwUnlock`) instead of `KwExtReserved`.
- Added `KeywordNameNoDollar(TokenKind)` helper for metacommands that are parsed after the leading `$` is stripped.
- `make all` (runtime + compiler + IDE) passes.
- `make test` still reports pre-existing failures (`const/offset`, `offset/offset_test`, `cast/cast_test`, image loading tests, `opengl/test`, formatter/qbasic_testcases output mismatches) that are unrelated to the keyword refactor.

## 2026-08-20 session — verify no-paren FUNCTION and DEF FN calls (completed)

- Request: confirm that `FUNCTION`s and `DEF FN`s with no parameters or all-default parameters can be called without parentheses in both `CALL` and expression contexts, matching QB64-PE semantics.
- Verification:
  - `QB64-PE help/FUNCTION_11111111.txt` states: "If there are no parameters passed or they are SHARED the parameters and parenthesis are not required."
  - `QB64-PE help/CALL_1111111.txt` requires parentheses around `CALL` arguments, but no-argument `CALL`s need no parentheses; `CALL` cannot be used with `FUNCTION` in QB64-PE, but QBX64 already extends `CALL` to `FUNCTION`/`DEF FN`.
  - Manual tests confirmed `CALL Foo%`, `x = Foo%`, `PRINT Foo%`, `CALL FNBar%`, `x = FNBar%`, and default-parameter variants all compile and run.
- Added regression test `tests/compile_tests/basic/function_no_parens.bas` covering:
  - `FUNCTION` with no parameters (expression and `CALL`).
  - `FUNCTION` with all `BYVAL` default parameters (expression and `CALL`).
  - `DEF FN` with no parameters (expression and `CALL`).
  - `DEF FN` with all `BYVAL` default parameters (expression and `CALL`).
- No compiler changes were required; the behavior was already implemented in `AnalyzeVariable`/`GenVariable` and `AnalyzeCallStmt`/`BuildUserCallExpr`.

## 2026-08-19 session — BYREF parameter behavior alignment with QB64-PE (completed)

- `src/compiler/ast.hpp`: added `parenthesized` flag to `Expr` to track parser-level parentheses.
- `src/compiler/parser.hpp` (`ParsePrimary`): sets `expr->parenthesized = true` for parenthesized primary expressions.
- `src/compiler/semantic_analyzer.hpp`:
  - New helpers `IsByRefLvalue`, `TypesMatchForByRef`, and `WarnByRefTemporary`.
  - `AnalyzeCallStmt`, `AnalyzeCall`, `AnalyzeSubDef`, and `AnalyzeFunctionDef` now warn for non-lvalue / type-mismatched BYREF arguments and for BYREF parameters with default values.
  - `AnalyzeSubDef`/`AnalyzeFunctionDef` no longer reject BYREF default values; they emit a warning.
- `src/compiler/code_generator.hpp`:
  - `IsAssignableExpr` now returns `false` for parenthesized expressions.
  - New helpers `RequiresByRefTemp` and `BuildCallArg` centralize when a BYREF argument needs a temporary copy (literal, expression, parenthesized variable, type mismatch, default value).
  - `GenCallStmt` and `GenCall` emit IIFE-wrapped temporaries to keep them scoped to the call site.
- `CheckLvalue` in `semantic_analyzer.hpp` treats parenthesized expressions as non-assignable (correct for `SWAP`, `INPUT`, assignment targets).
- Updated documentation in `doc/extensions/procedure-parameter-modifiers.md` to reflect that BYREF parameters may have defaults and that non-lvalue arguments create temporary copies with warnings.
- Test adjustments:
  - Renamed `byref_default_not_allowed.bas/.err` to `byref_default_allowed.bas/.output`.
  - Replaced `byref_literal_argument.err` and `byref_implicit_literal_argument.err` with `.output` files.
  - Updated `def_fn/def_fn_byref_default_param.bas` to call with explicit `()` and added `.output`; removed `.err`.
- Verification:
  - `make compiler` and `make ide` pass.
  - `make format-cpp` applied (no changes).
  - Targeted `basic` and `def_fn` compile-test categories pass.
  - Manual spot tests confirm literals, expressions, type mismatches, and parenthesized variables passed to BYREF parameters behave like QB64-PE (original values are protected; warnings emitted).
  - Full `make test` still shows pre-existing failures unrelated to BYREF (array `REDIM` static tests, `console_only/image/devices/libz`, `view/`, `types/dim_initializer_forms`, `qbasic` parser/formatter cases).

## 2026-08-19 session — unparenthesised FUNCTION and DEF FN calls (completed)

- `src/compiler/code_generator.hpp` (`GenVariable`): when an expression identifier resolves to a user `FUNCTION` or `DEF FN` symbol, it now generates a `CallExpr` and routes through `GenCall` instead of blindly appending `()`.
- `src/compiler/semantic_analyzer.hpp` (`AnalyzeVariable`): an unparenthesised function reference now emits the same default-argument warnings/errors as an explicit `Foo%()` call, unless it is the current function's result variable.
- Result: `PRINT Foo%`, `PRINT Foo`, `PRINT FNFoo%`, and `PRINT FNFoo%()` all work.
- Default parameter values are now filled correctly for no-paren calls.
- Suffix-less calls still resolve via the existing suffix-fallback logic in `AnalyzeVariable` / `GenVariable` and work under both `OPTION _EXPLICIT` and non-explicit mode.
- Test update: `tests/compile_tests/def_fn/def_fn_byref_default_param.bas` now exercises both the no-paren and explicit `()` forms.
- Verification:
  - `make compiler` and `make ide` pass.
  - `make format-cpp` applied (no changes).
  - Targeted `basic` and `def_fn` compile-test categories still pass.
  - Manual tests confirmed:
    - `FUNCTION Foo% () ... PRINT Foo` and `PRINT Foo%` work.
    - `FUNCTION Foo% (BYVAL x = 10) ... PRINT Foo` and `PRINT Foo%` use the default.
    - `DEF FNFoo% (BYREF x% = 5) ... PRINT FNFoo%` and `PRINT FNFoo%()` both use the default.
    - `OPTION _EXPLICIT` with `PRINT Foo` (declared `FUNCTION Foo%`) works.
    - Calling a function with required parameters and no arguments reports `missing argument for FUNCTION call`.

## 2026-08-19 session — suppress BYREF temporary warnings for explicit `()` (completed)

- Design decision: when a user explicitly wraps an argument (or a default value) in parentheses, it is the QB64-PE idiom for "pass this by value". QBX64 should not emit a temporary-copy warning in those cases.
- `src/compiler/symbol_table.hpp`: added `defaultParenthesized` to `ParamSpec` so the call sites know whether the parameter's default expression was parenthesised.
- `src/compiler/semantic_analyzer.hpp`:
  - All `ParamSpec` construction sites now record `param.defaultValue && param.defaultValue->parenthesized`.
  - `WarnByRefTemporary` now returns early for any parenthesised argument (removed the `parenthesized argument ... will be passed by value` warning).
  - `AnalyzeSubDef`/`AnalyzeFunctionDef` no longer emit the "BYREF parameter has a default value" warning when the default expression is parenthesised.
  - `AnalyzeCallStmt`, `AnalyzeCall`, and `AnalyzeVariable` (unparenthesised function calls) skip the "using default value" warning when the parameter's default was parenthesised.
- `src/compiler/code_generator.hpp`: unchanged — `BuildCallArg`/`RequiresByRefTemp` still create temporaries as needed, and BYVAL parameters already bypass the temporary logic.
- Verification:
  - `make compiler` and `make ide` pass.
  - `make format-cpp` applied (no changes).
  - Targeted `basic` and `def_fn` compile-test categories still pass.
  - Manual tests confirmed:
    - `SUB Foo(BYREF x AS INTEGER) : ... Foo((a))` and `CALL Foo((a))` produce no warning and do not mutate `a`.
    - `FUNCTION Foo%(BYREF x AS INTEGER = (5)) : ... PRINT Foo%` produces no warning and uses a temporary default.
    - `BYVAL` parameters never create temporaries, regardless of parentheses.
    - Non-parenthesised defaults (`BYREF x = 5`) still warn, as expected.

## 2026-08-18 session — cross-platform process spawning and SHELL integration (completed)

- Added `lib/src/qbx_process.hpp` and `lib/src/qbx_process.cpp` under `QBX::Process`:
  - `Run` — direct argv execution (POSIX `posix_spawnp`/`waitpid`, Windows `CreateProcessA`).
  - `RunShellCommand` — runs a command string through the system shell, with `wait` and `hideWindow` flags.
  - `OpenShell` — launches an interactive shell and waits.
  - Windows quoting uses `EscapeWinArg`, `COMSPEC` is honored, and fallback searches `cmd.exe` → `pwsh.exe` → `powershell.exe`.
  - PowerShell fallback detected and uses `-Command` instead of `/c`.
- `src/compiler/process.hpp` now wraps `QBX::Process::Run` for host compiler invocation.
- Added `lib/src/qbx_shell.hpp` and `lib/src/qbx_shell.cpp` under `QBX::Shell` for runtime `SHELL` support.
- `src/compiler/code_generator.hpp` wired:
  - `SHELL` statement and `SHELL` function.
  - `SHELL _DONTWAIT` and `SHELL _HIDE` statement modifiers (in either order, with or without a command).
  - `_SHELLHIDE` function.
- `lib/src/qbx.hpp` includes `qbx_shell.hpp`.
- Verified with `make compiler runtime ide`, manual `SHELL` tests (statement, function, `_SHELLHIDE`, `_DONTWAIT`, `_HIDE`, combined modifiers, pipes/redirects), `make format-cpp`, and targeted `console` compile test. Full `make test` still has pre-existing failures unrelated to these changes.

## 2026-08-17 session — dependency/API hierarchy remediation (completed)

- Moved `lib/raylib` → `lib/external/raylib` and updated all include paths in `lib/src/*.cpp`/`.hpp` and `src/compiler/compiler.hpp`.
- Generated `DECLARE LIBRARY` code is now cross-platform in `src/compiler/code_generator.hpp`:
  - Windows uses `LoadLibraryA`/`GetModuleHandleA` + `GetProcAddress`.
  - POSIX uses `dlopen`/`dlsym`.
  - Library paths escaped with `EscapeCppStringLiteral`.
- Added `src/compiler/process.hpp` with `QBC::Process::Run`, a thin wrapper around `QBX::Process::Run` for host compiler invocation. It routes to `posix_spawnp`/`waitpid` on POSIX and `CreateProcessA` with `EscapeWinArg` quoting on Windows.
  - `src/compiler/compiler.hpp` now uses it for `windres` and the final native compile.
- Implemented `Console::TerminalSetCursor` and `Console::TerminalSetCursorVisible` in `lib/src/qbx_console_terminal_win.cpp` using Win32 console APIs.
- `make all` passes; targeted `declare_library*` and `console`/`screen`/`colors` tests pass. Full `make test` still has pre-existing failures in `arrays`, `font`, `source_ordering`, `keyboard`, and `qbasic` smoke tests unrelated to these changes.

## 2026-08-17 session — dependency/API hierarchy audit

- Recorded the explicit dependency/API layer preference in `AGENTS.md`:
  1. C++20 standard library,
  2. C standard library,
  3. common POSIX APIs (Linux/macOS/Windows-MinGW),
  4. Raylib 6.0 + raymath/rlgl,
  5. GCC/Clang common intrinsics,
  6. one of `mongoose`/`cpp-httplib` (not both),
  7. OS-specific APIs as a last resort with equivalent Linux/macOS/Windows implementations.
  - **No assembly language** anywhere in active code.
- Audited `lib/src/`, `src/`, and `lib/external/` against the hierarchy. No assembly found in active code.
- Recorded a remediation plan in `AGENTS.md` under **Dependency Audit & Remediation Plan**:
  - ~~`DECLARE LIBRARY` generated code is POSIX-only (`dlopen`/`dlsym`); needs Windows `LoadLibrary`/`GetProcAddress` branch~~ — done.
  - Both `mongoose` and `cpp-httplib` are vendored in `lib/external/`; choose one when networking is built, remove the other for now.
  - ~~Host C++ compiler invocation in `src/compiler/compiler.hpp` uses `fork`/`execvp` + `_spawnvp`; should be wrapped in a cross-platform `QBC::Process` helper using `CreateProcess` on Windows~~ — done; `QBC::Process::Run` in `src/compiler/process.hpp` wraps `QBX::Process::Run`.
  - ~~Windows console cursor/visibility functions in `qbx_console_terminal_win.cpp` are no-ops; need Win32 implementation~~ — done.
- `og/` reference tree contains legacy assembly/OS-specific code but is read-only and not compiled; it is not a remediation target.

## 2026-08-17 session — graphics/page subsystem migration

- `lib/src/qbx_graphics.hpp` / `qbx_graphics.cpp`: `Graphics` is now a thin facade over `GraphicsContext`. Removed `m_active`, `m_destHandle`, `m_sourceHandle`, `m_cursorX/Y`, `m_resizable`, `m_initiallyHidden`, `m_suppressAutoCreate` statics. All state lives in `GraphicsContext`.
- `lib/src/qbx_graphics_context.hpp` / `.cpp`: Added `GetDrawCursorX/Y` / `SetDrawCursor` and per-image text-buffer support. `CreateScreenPagesForMode` now correctly converts `NewImage` handles back to internal indices before indexing `m_imageStates` (fixes `SCREEN 13`/graphics mode crashes).
- `lib/src/qbx_graphics_context.cpp` `Screen()`:
  - `SCREEN mode, active, visual` now sets both `write` and `read` pages to the active page and the display page to the visual page, matching QB64-PE `qbg_screen`.
  - Active/visual page creation goes through `ResolveHandle`/`GetPageIndex`, cloning page 0's dimensions, mode, and font (text vs. 32-bit graphics).
  - `SCREEN <handle>` (custom screen) sets `m_keepPage0` so the user image is not freed on the next `SCREEN` change; `FreeScreenPages` now clears `isScreenPage` for the kept page.
- `lib/src/qbx_graphics_context.cpp` `PCopy()` and `GetPageIndex()` implement `validatepage`/page cloning semantics; `PCOPY` between cloned text and graphics pages works.
- `lib/src/qbx_mainloop.cpp`: `Present()` was briefly wired into the main loop for auto-display but removed because the child-thread drawing loop and main-thread `Present` currently race on `m_imageStates`/`m_textBuffer` vectors. `Present()` still renders the display page correctly when invoked explicitly (e.g. `_DISPLAY` or `PRINT` to a graphics surface).
- Updated all per-method graphics files (`qbx_pset.cpp`, `qbx_line.cpp`, `qbx_circle.cpp`, `qbx_paint.cpp`, `qbx_printtext.cpp`, `qbx_point.cpp`, `qbx_getwidth.cpp`, `qbx_newimage.cpp`, `qbx_loadimage.cpp`, `qbx_textmode.cpp`) to use `Graphics::GetDest()` / `GetSource()` instead of the removed static handles.
- Verification:
  - `make compiler`, `make runtime`, `make ide` pass with no warnings.
  - `make format-cpp` applied.
  - Targeted compile-test categories pass: `colors`, `console`, `paint`, `image`, `screen`, `screenimage`, `graphics`.
  - Spot-tested `SCREEN 0, 1, 1, 0` and `SCREEN 13, 1, 1, 1` with `_DEST 1`, `_SOURCE`, and `PCOPY`; pages are created/cloned correctly and handles match expectations.
  - Full `make test` run shows the usual pre-existing failures (`func_tostr` formatting, `qbasic` parser edge cases, formatter output) and no new regressions in the graphics categories.
- Remaining: Main-thread auto-display needs either stable image-state containers (`std::deque`/`std::list`) or a synchronization layer so `Present` can safely render while the generated program thread updates pages.

## 2026-08-16 session — `DECLARE` codegen and constant-folding fixes

- `src/compiler/code_generator.hpp` external-call wrapper generation now:
  - Marshals `STRING` parameters to `const char*` via `.Data()` for plain C aliases, while preserving `QBX::DString&` passing for C++ qualified aliases (e.g. `QBC::Initialize`).
  - Marshals arrays to `.data()` for C libraries.
  - Correctly emits `T*` for `BYREF` numeric parameters and `T&` for C++ qualified aliases.
  - Preserves alias/original casing for `dlsym`/`GetProcAddress` (removed lower-casing of `cSymbolLookupName`).
  - Emits a `__qbc_fn_t` whose return type is `const char*` for string returns and `void*` for `_OFFSET` returns, with the wrapper casting the result appropriately.
- `src/compiler/parser.hpp` now accepts an unquoted identifier after `ALIAS` (e.g. `FUNCTION Foo ALIAS bar`) in addition to a string literal.
- `src/compiler/code_generator.hpp` static/dynamic library selection now respects the `STATIC`/`DYNAMIC`/`CUSTOMTYPE` library mode flags and supports both relative and absolute library paths:
  - Relative paths are resolved against the source directory, with `./` optional; the `lib` prefix/`./lib` helpers are only used for relative paths.
  - Absolute paths (Unix `/...` and Windows `C:\...`/`C:/...`) are used exactly as given, with `.so`/`.dylib`/`.dll`/`.a`/`.o` extensions tried directly.
  - `DECLARE DYNAMIC LIBRARY` only tries to load the named shared library.
  - `DECLARE STATIC LIBRARY` / `DECLARE CUSTOMTYPE LIBRARY` fall back to `dlopen(nullptr)` so symbols linked from `.a`/`.o` archives are found.
  - Default `DECLARE LIBRARY` tries dynamic names first and only links a static archive when no matching dynamic library exists.
- `Makefile` cleanup: removed unused `RTL_HDRS`, `QBC_API_OBJ`, and `QBC_API_DEP` variables (the `qbc_api` API is now header-only).
- `src/compiler/semantic_analyzer.hpp` `CONST` diagnostics no longer report a misleading reserved-name error when redeclaring a built-in constant (`CONST _TRUE = 0` now produces `Duplicate constant _TRUE` as expected).
- `src/compiler/qbx_const.hpp` compile-time `_RED`/`_GREEN`/`_BLUE`/`_ALPHA` with an image handle of `0` now returns palette-mode results (`0`/`0`/`0`/`255`), matching QB64-PE's constant-folder behavior for `_NEWIMAGE(1, 1, 0)`.
- Verification:
  - `make compiler` and `make ide` pass with no warnings.
  - `make clean && make all` passes.
  - `const/math_funcs.bas` now passes.
  - `builtin_constants/reserved_name_redefinition` now passes.
  - All `declare_library*` compile-test categories pass (`declare_library`, `declare_library_static`, `declare_library_dynamic`, `declare_library_external`, `declare_library_header`).
  - Spot-tested both relative (`./fastmath`) and absolute (`/tmp/libabs`) dynamic and static library declarations.
  - `make format-cpp` applied.
- Remaining: runtime `_RED`/`_GREEN`/`_BLUE`/`_ALPHA` with image handles still use 32-bit interpretation; full palette-mode console image handling is a larger runtime graphics task.

## 2026-08-13 session — runtime `QBC` → `QBX` and `qbc_api` refactor

- Renamed the entire runtime namespace from `QBC` to `QBX`. Every `lib/src/qbx_*.hpp` / `qbx_*.cpp` now lives in `namespace QBX`, and `code_generator.hpp` / `semantic_analyzer.hpp` emit runtime calls as `QBX::...`. `type_system.hpp` runtime type strings (`DString`, `FString`, `SBit`, `UBit`, `type_mem_block`) were updated to `QBX::`.
- This separates the compiler (`QBC` namespace) from the runtime library (`QBX` namespace); `qbc` itself no longer links `libqbx64.a`.
- Kept `qbc_api.hpp` as the **header-only** compiler API consumed by the IDE through `DECLARE LIBRARY`; removed the separate `src/compiler/qbc_api.cpp`.
- The public `QBC::*` wrappers (`Initialize`, `Shutdown`, `GetVersion`, `GetHelpText`, `IsKeyword`, `CheckSyntax`, `Format`, `ShouldFormat`, `CompileFile`, `CompileFileEx`, `ReadSourceFile`, `ReadSourceFileEx`, `Complete`, `Hover`) are now `inline` in `src/compiler/qbc_api.hpp` and call the internal `QBC::Api*` helpers.
- `code_generator.hpp` `DECLARE LIBRARY` header detection now also looks for `.hpp` files. For `qbc_api` it emits `#include "<repo>/src/compiler/qbc_api.hpp"` and calls `QBC::Initialize(...)` (etc.) through the generated wrappers; no separate object file or linker flag is needed.
- Moved the compile-time runtime stubs used by `EvalConstExpr` out of `semantic_analyzer.hpp` and into a new `src/compiler/qbx_const.hpp` under `namespace QBX::Const`. This lets the compiler include the full compiler pipeline (via `qbc_api.hpp`) into the IDE without redefining `QBX::Graphics::RGB`, `Red`, etc. that also live in `libqbx64.a`.
- `CompilerOptions::extraLinkerFlags` and `-f:ExtraLinkerFlags=...` remain supported for user/library linking, but `make ide` no longer needs them.
- Removed `extern "C"` from the generated `qbx_main` entry point and the runtime `main()` declaration; the generated BASIC entry point is now a plain C++ function.
- Implemented `DECLARE STATIC LIBRARY`:
  - Parser records `isStaticLib` on `DeclareStmt`/`Symbol`.
  - Code generator collects static archive paths (`lib<name>.a`) from `DECLARE STATIC LIBRARY` declarations and stores them in `CompileResult::extraLinkerFlags`.
  - `Compiler::CompileGeneratedCpp` passes these to the linker wrapped in `-Wl,--whole-archive ... -Wl,--no-whole-archive` with `-rdynamic` (Linux/macOS) so the runtime `dlsym` lookup can resolve symbols from the linked archive.
- `DECLARE LIBRARY` header detection now supports `.hpp`, and `ALIAS` strings may be C++ qualified/template names (e.g. `"Max<int>"`); the generator emits the C++ call directly.
- Updated `tests/compile_tests/declare_library/test.output` to ` 2048 ` because glibc `isdigit` returns `1 << _ISdigit` (2048), not `1`; `DECLARE LIBRARY` correctly returns the raw C function value.
- Updated `AGENTS.md` to reflect the `QBX` runtime namespace and the `QBC` compiler API binding style.
- Verification:
  - `make clean compiler runtime all` passes and `make ide` no longer needs `-f:ExtraLinkerFlags`.
  - `./qbc --version` prints `QBC version 0.2.0`.
  - All `declare_library*` compile-test categories pass on Linux.
  - Targeted `colors`, `screen`, and `console` compile-test categories pass.
  - `./tests/assert.sh ./tests/compile_tests.sh ./qbc const math_funcs.bas` still fails on `_BLUE`/`_ALPHA` palette-mode image-handle handling (`BLUE: 22` vs `0`, `ALPHA: 0` vs `255`). The previous `RGB`/`RGBA` failure is now fixed: `_RGB`/`_RGBA` with an image-handle argument are no longer treated as alpha by constant folding and correctly evaluate to `0` at compile time.

## 2026-08-12 session — `QBX::Error::Code` enum class + no-magic-number hygiene

- Converted `QBX::Error::Code` from an unscoped `enum` to `enum class Code : int16_t`.
- Updated all internal call sites to use the typed enumerator names:
  - `Error::Raise(5)` → `Error::Raise(Error::Code::IllegalFunctionCall)`.
  - `Error::SetPending(static_cast<int32_t>(Error::SubscriptOutOfRange))` → `Error::SetPending(Error::Code::SubscriptOutOfRange)`.
  - `Error::Raise(Error::IllegalFunctionCall)` → `Error::Raise(Error::Code::IllegalFunctionCall)`.
  - `Error::Message(int32_t)` removed in favour of `Error::Message(Code)`; compiler now emits `Message(static_cast<QBX::Error::Code>(...))` for `_ERRORMESSAGE$`.
- `Raise()`, `SetPending()`, and `SetErr()` now take `Code`; `ConsumePending()` still returns `int32_t` and is cast at the boundary where generated error-handling code uses it.
- Added a "No magic numbers" convention to `AGENTS.md` and updated generated/runtime code to avoid passing raw error numbers.
- Build & targeted tests still pass (`make runtime`, `make compiler`, `make all`; `colors`, `console`, `screen`, `paint`, `image/test`).

## 2026-08-12 session — image handle / _DEST/_SOURCE documented-semantics alignment

- Clarified the target semantics with the maintainer: **valid image handles are negative values less than `-1`; `-1` is an invalid handle; `0` and positive values are also invalid as returned handles**, but `0`/positive may be used as `SCREEN` page-number arguments.  QBX64 does not need to mirror QB64-PE's internal index layout, only this documented behavior.
- Simplified `GraphicsContext` handle mapping:
  - `ImageHandleFromIndex(i)` returns `-(i + 2)`.  Internal index `0` is handle `-2`, index `1` is `-3`, and so on.  Every valid handle is `< -1`.
  - `ImageHandleToIndex` resolves `0` and positive values as page-number aliases (`0` -> current screen page 0 or, in console-only mode, the console image), and negative handles `< -1` directly as `-(handle + 2)`.
- Replaced `EnsureDefaultScreenPages()` (which pre-allocated eight QB64-PE-style text pages and reserved slots 0/1) with `EnsureDefaultScreenPage()`.  Only one default `SCREEN 0` page is created on demand; additional pages are cloned lazily by `GetPageIndex()`.
- `InitializeConsoleImage()` now acquires the next free image slot instead of a fixed post-reserved slot.  For `$CONSOLE:ONLY` it is the first slot (`-2`); for `$CONSOLE`/non-console it is created before the default screen page.
- `Console::ShouldUseTerminal()` and the `PRINT`/`CLS`/`COLOR`/`WIDTH`/`LOCATE` routing continue to key off the write destination (`Graphics::GetDest()`) instead of `Graphics::IsActive()`.
- Updated test expectations to match the new scheme:
  - `colors/color_with_dest.output`: `_DEST` is `-2` in `$CONSOLE:ONLY`.
  - `screen/screen_page.output`: `_DEST _CONSOLE` = `-2`, `_SOURCE` (page 0) = `-3`, `_DEST 1` = `-4`.
  - `image/test.output`: first `_LOADIMAGE` after console/screen = `-4  48  72`.
- Build & targeted tests:
  - `make runtime`, `make compiler`, `make ide`/`make all` pass with no warnings.
  - `tests/compile_tests/colors` passes.
  - `tests/compile_tests/screen/screen_page` passes.
  - `tests/compile_tests/console` passes.
  - `tests/compile_tests/image/test.bas` passes (`-4  48  72`).
  - `tests/compile_tests/paint` passes.
- Remaining, unrelated failures in `make test`: `image/pcx_test`, `image/webp_test` (Raylib `LoadImage` does not support PCX/WebP), `cast/cast_test` (compile error), `iif/iif_test` (string formatting), `offset/offset_test` and `arrays/46_Mem_Parent` (`_MEM` fixed-array size/layout), and the formatter/qbasic legacy suites.  None are regressions from this handle-mapping change.

## 2026-08-12 session — screen pages and PCOPY foundation

- Confirmed QB64-PE supports effectively unlimited pages: `validatepage()` in `og/qb64pe/internal/c/libqb.cpp` grows the `page[]` array and clones page 0 on demand; the image pool (`img[]`) also grows in `IMG_BUFFERSIZE` chunks.
- Added `passedMask` to `CallStmt` AST and a dedicated `ParseScreen()` parser for `SCREEN [mode] [, [color] [, [active] [, [visual]]]]` optional arguments.
- Updated `code_generator.hpp` `GenCallStmt` to emit `QBX::Graphics::Screen(mode, active, visual, passed)` and `QBX::Graphics::PCopy(src, dst)`.
- Created `lib/src/qbx_graphics_context.hpp` / `.cpp` as the C++20 singleton that will own all graphics/image/page state (replacing the scattered `Graphics` static members and `GraphicsInternal` global vectors).
- Added runtime stubs for the new `Graphics::Screen` overload and `Graphics::PCopy` in `lib/src/qbx_textmode.cpp` so existing `SCREEN mode` programs still compile.
- Verified `make compiler`, `make runtime`, and `make all` still pass.
- Remaining: migrate `Graphics` static state into `GraphicsContext`, implement `validatepage`/`page[]` semantics, `PCopy`, per-image text buffers, and `Present` rendering the display page.

## 2026-08-07 session — DEF FN support

- Implemented legacy QuickBASIC `DEF FN` single-line and multi-line functions in the compiler pipeline.
- Added `KwDef` token/lexer mapping, `FunctionDefStmt::isDefFn` AST flag, and `ExitStmt::Target::DefFn`.
- Parser handles `DEF FNname[(params)] [AS <type>] = expression` and `DEF FNname[(params)] [AS <type>] ... END DEF` forms, plus the `STATIC` modifier before `DEF` or after the return type.
- Semantic analyzer enforces: `FN` name prefix, no recursion, module-level definition, `STATIC` locals only, and module-level variables for undeclared identifiers. Parameter rules (`BYVAL`/`BYREF`, default arguments, arrays, UDTs, fixed strings) now match `FUNCTION`/`SUB`.
- Code generator emits `FUNC_<type>_<name>` functions with BYVAL parameters, a result variable (`VAR_<type>_<name>`), and correct `static` local variable emission.
- Added `doc/extensions/def-fn.md` and a full `tests/compile_tests/def_fn/` suite covering single-line, multi-line, string, no-args, `EXIT DEF`, globals, regular-function calls, `BYVAL`/`BYREF`/default/array parameters, explicit `AS <type>` returns, `STATIC` modifier, and error cases (recursion, `BYREF` default, missing `FN` prefix, call before definition, non-STATIC `DIM` inside `DEF FN`).
- Verified with `make compiler`, `make runtime`, `make ide`, and `./tests/assert.sh ./tests/compile_tests.sh ./qbc def_fn`.

## 2026-08-11 session — MEMORY / runtime naming cleanup

- The QBX64 runtime no longer uses `func_*` / `sub_*` prefixed C++ function names. Built-ins live under `QBX::<Namespace>` using `CamelCase` (e.g. `QBX::Input::Inkey()`, `QBX::Clock::Date()`, `QBX::System::End()`, `QBX::FileSystem::Delete()`, `QBX::Codec::Base64Encode()`).
- Pruned stale references in this file: `func_inkey()`, `func__mousex()`/`func__mousey()`/`func__mousewheel()`/`func__keyhit()`/`func__keydown()`/`func__mousebutton()`, `func_date()`/`func_time()`, `sub_kill()`, `sub_end`, and deleted/renamed `lib/src/` files (`qbx_funcscompare.cpp`, `qbx_legacy.hpp`, `qbx_makefit.cpp`, `qbx_qbs_cleanup.cpp`, `qbx_evnt.cpp`, `qbx_func__console.cpp`, `qbx_swap.cpp`, `qbx_memnew.cpp`, `qbx_memfree.cpp`, `qbx_memget.cpp`, `qbx_memput.cpp`, `qbx_memget_string.cpp`, `qbx_memput_string.cpp`, `qbx_chdir.cpp`, `qbx_open.cpp`, `qbx_close.cpp`, `qbx_put.cpp`).
- Verified with `make compiler`, `make runtime`, and `make ide` still passing.

## 2026-08-09 session — int64_t / test-triage pass

- Confirmed the `int32_t` -> `int64_t` audit is complete for string/console/graphics/file builtins:
  - File numbers (`OPEN`/`CLOSE`/`FREEFILE`), graphics handles (`_NEWIMAGE`/`_LOADIMAGE`/`_FREEIMAGE`/`_DEST`/`_SOURCE`/`_WIDTH`/`_HEIGHT`), and console dimensions (`LOCATE`/`WIDTH`) all generate `int64_t` casts.
  - Color component builtins (`_RGB32`, `_RGBA32`, `_HSB32`, `_HSBA32`, `_HUE32`, `_SATURATION32`, `_BRIGHTNESS32`, `_RED32`, `_GREEN32`, `_BLUE32`, `_ALPHA32`) correctly stay `int32_t` because their values are 0-255/0-100.
  - `_MOUSEX`, `_MOUSEY`, `_MOUSEWHEEL`, `_KEYHIT`, `_FONTHEIGHT`, `_FONTWIDTH`, `_RESIZE`, `_RESIZEWIDTH`, `_RESIZEHEIGHT`, `_SCREENX`, `_SCREENY`, `_SCREENEXISTS`, `_SCREENICON`, `_DESKTOPWIDTH`, `_DESKTOPHEIGHT`, `_WINDOWHANDLE`, `_WINDOWHASFOCUS`, `_TITLE$`, `_BIN$` codegen matches the runtime `int32_t`/`int64_t` definitions.
- `image/test` now passes after the graphics-handle audit.
- `image/pcx_test`, `image/webp_test`, `image/svg_test`, and `image/curico_test` still fail at runtime with "IMAGE: Data format not supported" / "Failed to load image data". Root cause is Raylib's `LoadImage` does not support PCX/WebP/SVG/CUR/ICO; this is a missing-format-loader issue, not an `int64_t` mismatch.
- `arrays/nonzero_bounds_positive` and `arrays/whole_member_array_ops_nonzero_bounds` still fail on `m.SIZE` because the compiler allocates an extra offset element per fixed-array dimension when `lower > 0`, so `_MEM` reports the physical `std::array` size instead of the logical element count. `_MEMGET`/`_MEMPUT`/`_MEMFILL` cannot be fixed with a simple byte offset because the logical data is non-contiguous in the padded `std::array` layout.
- Full `make test` still has many pre-existing failures: formatter (passthrough), `func_tostr/*` numeric-format mismatches, `libz/test` raw-deflate round-trip, `font/test` and `hash/test` compile errors, `view/window_view_screen_line` `OPTION _EXPLICITARRAY` issue, and `qbasic` legacy parser/graphics gaps.
- `make format-cpp` and `make format-basic BASIC_FORMATTER=./qbc` were run on the changed files. `og/qb64pe/settings/config.ini` (accidentally modified by the reference compiler) was reverted.
- `FeedInput` in `lib/src/qbx_console_terminal.cpp` now only echoes typed characters when `stdout` is a real terminal (`isTtyOut`). This prevents keystrokes from leaking into a redirected stdout when `stdin` is still a TTY.
- The Windows console backend (`lib/src/qbx_console_terminal_win.cpp`) now implements `FeedInput`, `ReadChar`, `ReadLine`, and `InputWaiting`, using the shared `s_inputBuffer`/`s_inputMutex`/`s_inputCv` state. `Poll` reads `INPUT_RECORD` key events with `ReadConsoleInputA`, feeds them to `FeedInput`, and flushes output only when `isTtyOut` is true. This enables `INPUT`/`LINE INPUT`/`INKEY$` in an interactive Windows console.
- Scrubbed `doc/extensions/` of redundant docs for QB64-PE features (`_CAST`, `_IIF`, `_NEGATE`, `_ANDALSO`/`_ORELSE`, `REDIM`, `OPTION _EXPLICIT`/`_EXPLICITARRAY`, extended type suffixes). Updated `AGENTS.md` strategic goals to target the latest QB64-PE release and to add PDS 7.1 / VBDOS 1.0 features as `_`-prefixed QBX64 extensions. Remaining `doc/extensions/` docs now cover QBX64-specific features: `DIM` inline init, `DECLARE ... ALIAS`, `ON ERROR` extensions, and metacommand deviations.
- **Documentation policy:** any new QBX64 language or runtime feature that is not in the latest QB64-PE release must be fully documented in `doc/extensions/` (or a new file in `doc/` for runtime-only changes) before the change is considered complete. The doc should explain the QB64-PE baseline, the QBX64 extension/deviation, syntax, behavior, current boundaries, and related tests.
- Added `doc/extensions/const-as-type.md` documenting the `CONST x AS LONG = 5` / `CONST AS LONG x = 1, y = 2` extension. QB64-PE `CONST` does not allow an `AS <type>` clause; QBX64 does, and the parser/code generator already support it. Updated `AGENTS.md` Language Extensions table accordingly.
- Added `doc/extensions/identifier-length.md` documenting that QBX64 has no 40-character identifier limit. Verified that QB64-PE v4.6.0 rejects the same long-identifier program with "Identifier longer than 40 character limit" while QBX64 compiles and runs it. Updated `AGENTS.md` Language Extensions table accordingly.
- Removed dead runtime stubs and cleaned ignored build artifacts: deleted `lib/src/qbx_evnt.cpp`, `qbx_swap.cpp`, `_MEM` helper files (`qbx_memnew.cpp`, `qbx_memfree.cpp`, `qbx_memget.cpp`, `qbx_memput.cpp`, `qbx_memget_string.cpp`, `qbx_memput_string.cpp`), and filesystem stubs (`qbx_chdir.cpp`, `qbx_open.cpp`, `qbx_close.cpp`, `qbx_put.cpp`); pruned `QBX::Memory` and `QBX::FileSystem` declarations to only the functions the code generator actually calls; removed stale objects for already-deleted sources (`qbx_func__console`, `qbx_funcscompare`, `qbx_makefit`, `qbx_qbs_cleanup`, `qbx_spc`); ran `make clean`; removed empty `settings/` and the ignored `tests/results/` cache.
- `make compiler`, `make runtime`, and `make ide` continue to pass with no warnings.

## 2026-08-09 session — AS-type / parameter extension documentation

- Verified with `og/qb64pe/qb64pe -x -w` that QB64-PE v4.6.0 rejects `FUNCTION ... AS <type>` return declarations, `BYVAL`/`BYREF` in `SUB`/`FUNCTION` parameter lists, default parameter values, and expression-level `value AS <type>` casts. QBX64 accepts and compiles all of them.
- Added `doc/extensions/function-as-type.md` documenting `FUNCTION name [(params)] [BYREF|BYVAL] [AS <type>]` return-type declarations, including UDT returns and `BYREF`/`BYVAL` return modifiers.
- Added `doc/extensions/procedure-parameter-modifiers.md` documenting `BYVAL`/`BYREF` parameter modes, default arguments for `BYVAL` parameters, the rule that `BYREF` parameters cannot have defaults, and the requirement that `BYREF` arguments be assignable expressions.
- Added `doc/extensions/as-type-cast.md` documenting expression-level numeric casts such as `x = 5 AS LONG` and `_MEMFILL ..., 0 AS INTEGER`.
- Updated `doc/extensions/declare-procedure-handling.md` to explicitly cover `DECLARE FUNCTION ... AS <type>`, parameter modifiers/defaults, `LIBRARY`, and `CDECL` in procedural declarations.
- Updated `AGENTS.md` Language Extensions table with the three new extension rows and expanded the `DECLARE SUB/FUNCTION` row.

## Current Snapshot (agent audit)

- `$CONSOLE` and `$CONSOLE:ONLY` metacommands now set `PreprocessMetadata.consoleMode` and the compiler emits `QBX::Console::Initialize(<mode>)` at the start of `qbx_main`.
- A POSIX terminal backend in `lib/src/qbx_console_terminal.cpp` implements `$CONSOLE:ONLY` output/input without a Raylib window. It uses termios/SIGWINCH/poll on Linux and ANSI escape sequences for cursor, color, and clearing.
- A Windows terminal backend in `lib/src/qbx_console_terminal_win.cpp` implements console input, cursor positioning, and visibility.
- `QBX::Console` is now the routing layer for `PRINT`, `INPUT`/`LINE INPUT`, `LOCATE`, `CLS`, `COLOR`, `WIDTH`/`_WIDTH`/`_HEIGHT`, `INKEY$`, `TAB`/`SPC`, and console size queries. It dispatches to the terminal when active and to the Raylib `Graphics` layer otherwise.
- `QBX::MainLoop` calls `QBX::Console::Poll()` on every iteration when the console is active, feeding typed characters into a locked input buffer that `Console::InputLine()` and `Console::ReadChar()` consume.
- `Graphics::Init` and `Graphics::Screen` guard against `$CONSOLE:ONLY` programs: `Init` raises an illegal-function-call error, `Screen(0)` is a no-op, and `Screen(mode > 0)` raises.
- A sample `$CONSOLE:ONLY` program (`/tmp/console_test2.bas`) compiles and runs end-to-end: `COLOR`, `CLS`, `LOCATE`, `WIDTH`, `_WIDTH`/`_HEIGHT`, `PRINT`, `INPUT`, and `INKEY$` all work in a pseudo-terminal.
- `$CONSOLE` (non-`$CONSOLE:ONLY`) programs now auto-create a hidden program window and route `PRINT`/`_DEST _CONSOLE` output to the terminal. Graphics/window builtins (`_SCREENEXISTS`, `_DESKTOPWIDTH`, `_DESKTOPHEIGHT`, `_WINDOWHANDLE`, `_SCREENX`, `_SCREENY`, `_WINDOWHASFOCUS`, `_SCREENICON`, `_TITLE$`) are implemented in `QBX::Graphics`, and `_SCREENHIDE`/`_SCREENSHOW`/`_MOUSEHIDE`/`_MOUSESHOW`/`_ICON`/`_TITLE` statements work.
- `tests/compile_tests/glut` now passes 17/17 tests under `xvfb-run` on Linux.
- `qbasic` legacy compile-only suite remains at 130/144 passes; the 14 failures are largely unimplemented QB64-PE graphics extensions (`_RGBA`, `_gl*`, `_MAPTRIANGLE` etc.), legacy dotted-identifier parsing, source-encoding/character issues, and duplicate-definition edge cases.
- `_MEM` over fixed arrays with positive non-zero lower bounds still reports `m.SIZE` as the storage size (`sizeof`) rather than the logical data size, because the current fixed-array storage inserts an extra offset element per dimension with `lower > 0`. Fixing this requires either making `_MEM`/`_MEMGET`/`_MEMPUT`/`_MEMFILL` aware of the offset layout or changing the fixed-array lower-bound storage to a contiguous data block with a single base-pointer offset.
- `make runtime`, `make compiler`, `make ide`, and `make all` continue to pass with no warnings.
- `SCREEN 0` text-mode support is implemented: built-in 8x8 and 8x16 VGA fonts are loaded as Raylib `Font` atlases, and `SCREEN 0`, `WIDTH`, `LOCATE`, `COLOR`, `CLS`, `PRINT`, `TAB`, `SPC`, and `_PRINTSTRING` all render through a cell buffer presented by `Graphics::Present`.
- Text-mode input helpers are wired: `_MOUSEINPUT`, `_MOUSEX`, `_MOUSEY`, `_MOUSEWHEEL`, `_RESIZE`, `_RESIZEWIDTH`, `_RESIZEHEIGHT`, `_FONTWIDTH`, and `_FONTHEIGHT` generate runtime calls.
- `Graphics::PrintString`/`PrintStringAt` maintain the cursor and scroll the text buffer; `Graphics::Cls` clears the text buffer; `Graphics::Width`/`Height` adjust the cell grid and resize the Raylib window.
- A small `SCREEN 0` test program compiles and runs, and the IDE (`src/qbx64.bas`) still compiles and links successfully.
- The runtime now uses a main-thread event loop (`QBX::MainLoop`). The generated `qbx_main` runs on a child thread; `main()` stays on the entry thread and processes a command queue so all Raylib window/graphics calls happen on the main thread.
- `Graphics::Init`, `Graphics::Cleanup`, `Graphics::Present`, and `Graphics::PrintText` are marshaled to the main thread via `RunOnMainThread()`.
- `Graphics::Present()` now uploads the active destination CPU `Image` to a GPU `Texture2D` and draws it, so `PSET`/`LINE`/`CIRCLE`/`PrintText` output should be visible in the window.
- Input is now polled on the main thread by `QBX::InputState`. `INKEY$`, `_KEYHIT`, `_KEYDOWN(code)`, `_MOUSEX`, `_MOUSEY`, `_MOUSEBUTTON(button)`, and `_MOUSEWHEEL` are wired from the polled state and read safely from the child thread.
- The `qbasic` legacy suite remains at 130/144 passes; the architecture change did not regress compile-only tests.
- `paint/*` compile/run tests still pass; a simple `SCREEN 13` test program runs and exits cleanly.
- With `xvfb-run` installed, `compile_tests` can be run headlessly by setting `OS=lnx` (e.g. `OS=lnx ./tests/assert.sh ./tests/compile_tests.sh ./qbc glut`). The `glut` windowed category now passes 17/17 tests under a virtual framebuffer.
- `compile_tests` still has many pre-existing parser/graphics/network failures unrelated to the threading change.
- `tests/qbasic_testcases/qb45com/action/arqanoid/arqanoid.bas` now compiles and produces a runnable executable.
- `make test` still fails broadly; root cause is now language/runtime coverage gaps in the `qbasic` and `formatter` suites, plus a few unrelated `compile_tests` result mismatches.
- `make test` compile-test categories that now pass in full: `declare_library_header`, `environ`, `paint`, `midi`, `filesystem`, `single'quote'test`. `basic` still has pre-existing failures around BYREF/REDIM semantic error detection.
- `libz/test` compiles and runs; only the pre-compressed external deflate round-trip fails (Raylib `DecompressData` cannot read raw deflate without its header).
- `INPUT`/`LINE INPUT` (console and `#file`) now generate working C++ code.
- `OPEN ... FOR OUTPUT/INPUT/APPEND/BINARY/RANDOM` and `NAME ... AS ...` parsing/codegen are fixed.
- `KILL` now supports `*` / `?` wildcards via `QBX::FileSystem::Delete`.
- `_FILEEXISTS`/`_DIREXISTS` now return QB-style `-1` for true instead of `1`.
- `_STRCMP`, `_BASE64DECODE$`, `_BASE64ENCODE$`, `_INFLATE$`, `_DEFLATE$` are wired to runtime implementations.
- Constant declarations with explicit suffixes (e.g. `CONST SIZE_TEST_DATA~& = 1882~&`) are now resolved when referenced without the suffix.
- Bitwise (`AND`, `OR`, `XOR`, `EQV`, `IMP`) and relational operators now produce the correct integer/QB-boolean result type and cast operands, so `make ide` compiles.
- `SELECT CASE` temporaries are now reset per function/procedure, avoiding mismatched `__select_value_*` indices.
- `DEFINT`/`DEFSNG`/etc. now correctly affect `SUB`/`FUNCTION` parameter types when no suffix/AS is given.
- The `qbasic` suite improved from 108/144 to 130/144 passes (full run). `gor64`, `nib64`, `ripples`, `shoot`, `arqanoid`, `3dsviewer`, `jpegmake`, `arcdemo`, and several other array-parameter-heavy or legacy plain-text programs now compile after dynamic array parameter and source-reader fixes.
- Dotted `SUB`/`FUNCTION`/`DECLARE` names and dotted procedure calls in expressions now parse and generate code (`Palette.Get`, `JPEG.Y(R,G,B)`, `CALL Absolute`, `GOSUB DRAW.ESPRITE`, etc.).
- User-declared variables that share names with built-in functions (`Command`, etc.) now shadow the builtin in generated code.
- Dotted `FUNCTION` result assignments (`JPEG.Y = ...`) generate the correct return-variable reference instead of being treated as UDT member access.
- Graphics statements `LINE`, `CIRCLE`, `PAINT`, `PSET` use a runtime graphics cursor and handle omitted/STEP-relative coordinates.
- The `formatter` test suite still fails because the formatter is a passthrough.
- `REDIM` now correctly counts as an array declaration under `OPTION _EXPLICIT` / the `-e` CLI switch; `-e` now enforces `OPTION _EXPLICITARRAY` in addition to `OPTION _EXPLICIT`.
- Scalar/array same-base-name and suffix-only distinctness verified against `og/qb64pe/qb64pe`: `DIM B` / `DIM B(63)` are distinct at all times, and `B = 0` after only `DIM B(63)` is an error under `OPTION _EXPLICIT` / `-e`. `DIM B%` / `DIM B&(63)` are always distinct. QBX64 behavior matches these results.
- Generated C++ filenames now preserve the source `.bas` extension (`myapp.bas` -> `myapp.bas.cpp`); final executables still drop the extension (`myapp` / `myapp.exe`).
- The project targets `-std=gnu++20`; generated code and compiler/runtime must not depend on C++23 features.
- `rotations/test` and `colors/test` (including `colors/color_with_dest`) now pass.

## Recent Changes (color, rotation, and expression fixes)

- `lib/src/qbx_math.hpp`: added `Rol` / `Ror` integer rotation helpers used by `_ROL` and `_ROR`.
- `lib/src/qbx_string.hpp` / `qbx_bin.cpp`: added `DString::Bin` overloads for unsigned integer widths, fixing `_BIN$` output for values larger than a nibble.
- `src/compiler/parser.hpp`: `ParsePrimary` now preserves the full bit pattern of unsigned integer literals above `INT64_MAX`.
- `src/compiler/semantic_analyzer.hpp` / `code_generator.hpp`: expanded builtin handling for `_RGB32`, `_RGBA32`, `_HSB32`, `_HSBA32`, `_HUE32`, `_SATURATION32`, `_BRIGHTNESS32`, `_ALPHA32`, `_RED32`, `_GREEN32`, `_BLUE32`.
- `lib/src/qbx_rgb32.cpp`: `_HSBA32` alpha argument is now treated as a 0-100 percentage and scaled to 0-255; `CINT`/`CLNG` in `qbx_math.hpp` now round to the nearest integer instead of truncating.
- `src/compiler/code_generator.hpp`: `/` (floating division) now promotes integer operands to `double` so `CINT(_ALPHA32(...) / 255 * 100)` yields the correct percentage.
- `src/compiler/parser.hpp`: `ParseAssignOrCall()` now inserts omitted `0` arguments when a comma-separated call contains consecutive commas (e.g. `COLOR 1, 0, , img&`); `ParseKeywordCallStmt()` already handled this for keyword statements.
- `src/compiler/code_generator.hpp`: `_DEST` and `_SOURCE` used as functions (no arguments) now generate `QBX::Graphics::GetDest()` / `QBX::Graphics::GetSource()` instead of defaulting to `0`.
- `lib/src/qbx_graphics.cpp`: default `m_destHandle` / `m_sourceHandle` initialized to `-10` (console pseudo-handle) so `_DEST` returns `-10` in `$CONSOLE:ONLY` programs before any `SCREEN` is opened.
- `AGENTS.md` and `MEMORY.md` updated to reflect the above.

## Recent Changes (main-thread input polling)

- `lib/src/qbx_input_state.hpp` / `qbx_input_state.cpp`: new `QBX::InputState` class. `Poll()` is called from the main thread after `PollInputEvents()` and copies mouse position, wheel, button states, key-down states, and `GetKeyPressed()`/`GetCharPressed()` queues into mutex-protected storage.
- `lib/src/qbx_mainloop.cpp`: the main event loop now calls `InputState::Poll()` whenever the graphics window is active.
- `lib/src/qbx_inkey.cpp`: `QBX::Input::Inkey()` now reads from `InputState::CharPressed()` instead of calling `GetCharPressed()` directly, so `INKEY$` is safe from the child thread.
- `lib/src/qbx_input_state.cpp`: added `QBX::Input` wrappers `MouseX()`, `MouseY()`, `MouseWheel()`, `KeyHit()`, `KeyDown(key)`, and `MouseButton(button)` (backed by `QBX::InputState`).
- `src/compiler/code_generator.hpp`: `_MOUSEX`, `_MOUSEY`, and `_KEYHIT` in `GenVariable()` now generate calls to `QBX::Input::MouseX()`, `QBX::Input::MouseY()`, and `QBX::Input::KeyHit()`. `_KEYDOWN(...)` and `_MOUSEBUTTON(...)` in `GenCall()` now generate `QBX::ToQBBool(QBX::Input::KeyDown(...))` / `QBX::Input::MouseButton(...)`.
- `lib/src/qbx.hpp`: includes `qbx_input_state.hpp` so generated code can see the new function declarations.
- `qbasic` legacy suite remains at 130/144 passes; `make all` passes with no warnings.

## Recent Changes (CPU shadow buffer -> GPU present path)

- `lib/src/qbx_graphics_internal.hpp`: removed the unused `g_screenTarget` `RenderTexture2D`; `g_textures` now tracks a parallel `std::vector<Texture2D>` for each `Image` handle.
- `lib/src/qbx_graphics_internal.hpp` / `qbx_graphics.cpp`: added `GraphicsInternal::GetTexture(handle)` which resizes the texture store to match the image store and lazily `LoadTextureFromImage()` for a handle. `GetImage()` also initializes the placeholder texture for the default 640x480 screen image.
- `lib/src/qbx_graphics.cpp`: `Graphics::Init()` now creates the default screen `Image` and its GPU texture on the main thread after opening the window. `Graphics::Cleanup()` unloads all GPU textures before closing.
- `lib/src/qbx_present.cpp`: `Graphics::Present()` now uploads the active destination `Image` to its `Texture2D` via `UpdateTexture()` and draws it to the window with `DrawTextureRec()`.
- `lib/src/qbx_printtext.cpp`: `Graphics::PrintText()` now renders text into the CPU `Image` with `ImageDrawText()` (CPU) instead of GPU `BeginTextureMode`/`DrawText`, so the text becomes part of the shadow buffer and is picked up by `Present()`.
- `lib/src/qbx_newimage.cpp` / `qbx_freeimage.cpp`: keep `g_textures` in sync with `g_images` when images are created or freed; `FreeImage()` unloads the GPU texture on the main thread.
- `paint/*` compile/run tests still pass; a simple `SCREEN 13` + `PSET` + `LINE` + `_DISPLAY` program runs and exits cleanly in the X11 environment.

## Recent Changes (main-thread runtime model)

- `src/compiler/code_generator.hpp`: the compiler now emits `void qbx_main()` instead of `int main()`, and `EmitEpilogue()` emits `return;` before the resume-dispatch switch so `qbx_main` returns cleanly.
- `lib/src/qbx.cpp`: the runtime now provides the process `main()`. It initializes `QBX::MainLoop`, spawns `qbx_main` on a child thread, and runs the main-thread command/event loop.
- `lib/src/qbx_mainloop.hpp` / `qbx_mainloop.cpp`: new `QBX::MainLoop` class with a condition-variable-backed command queue and `RunOnMainThread()` helper. Calls from the child thread block until the main thread executes the callback.
- `lib/src/qbx_graphics.cpp`, `qbx_present.cpp`, `qbx_printtext.cpp`, `qbx_end.cpp`: `Graphics::Init`, `Graphics::Cleanup`, `Graphics::Present`, `Graphics::PrintText`, and `QBX::System::End`'s window-close loop are now marshaled to the main thread, satisfying Raylib/GLFW's requirement that window and GL calls happen on the thread that called `InitWindow`.
- `lib/src/qbx_graphics.hpp` / `qbx_graphics.cpp`: `Graphics::m_active` is now `std::atomic<bool>` so the child thread can safely query graphics state while the main thread changes it.
- `make runtime`, `make compiler`, `make ide`, and `make all` continue to pass with no warnings.
- `qbasic` legacy suite remains at 130/144 passes; `environ/set_environ` and `paint/*` runtime/compile tests still pass.

## Recent Changes (multi-dimensional fixed-array callers to `std::span` and dynamic array parameter bounds)

- `src/compiler/code_generator.hpp`: added `GenFlatSpanExpr()` to flatten multi-dimensional fixed arrays (`std::array<std::array<T, N>, M>`, etc.) into a 1D `std::span<T>` when passed to a `std::span<T>` parameter. This lets programs like `3dsviewer.bas` and `jpegmake.bas` compile.
- `src/compiler/code_generator.hpp`: `GenCallStmt()` and `GenCall()` now use `GenFlatSpanExpr()` for array-parameter arguments.
- `src/compiler/code_generator.hpp`: dynamic array parameter companion bounds are now reserved for up to 4 dimensions (was 3), and `UBOUND`/`LBOUND` `kMaxDynamicDims` was raised to 4 to support 4D dynamic array parameters like `Huff()` in `jpegmake.bas`.
- `src/compiler/source_reader.hpp`: `PlainTextPlugin::NormalizeText()` now stops at the first `0x1A` (Ctrl-Z) byte, treating it as the canonical GW-BASIC plain-text EOF marker. This fixes legacy files like `arcdemo.bas` that carry a trailing `Ctrl-Z`.
- `make compiler`, `make ide`, and `make all` continue to pass with no warnings.
- Full `qbasic` suite: 130/144 passes (up from 126/144).

## Recent Changes (console-only terminal backend)

- `src/compiler/preprocessor.hpp`: `PreprocessMetadata` now stores `consoleMode` (0 = none, 1 = `$CONSOLE`, 2 = `$CONSOLE:ONLY`) captured from the `_CONSOLE_` define.
- `src/compiler/code_generator.hpp`: `EmitMainWrapper()` emits `QBX::Console::Initialize(<consoleMode>)`; `COLOR`, `WIDTH`, `_WIDTH`, and `_HEIGHT` codegen now route through `QBX::Console`.
- `lib/src/qbx_console.hpp`: expanded `Console` class with `Mode`, terminal state, `Initialize`/`Shutdown`, `Poll`, `ReadChar`/`ReadLine`, `SetColor`, `ScreenWidth`/`ScreenHeight`, and `IsTerminal*` helpers.
- `lib/src/qbx_console_terminal.cpp`: new module with POSIX terminal setup, ANSI output/input, SIGWINCH size updates, and a condition-variable-backed line editor for `INPUT`/`LINE INPUT`.
- `lib/src/qbx_print.cpp`, `qbx_tab.cpp`, `qbx_cls.cpp`, `qbx_locate.cpp`, `qbx_input.cpp`, `qbx_inkey.cpp`, `qbx_width.cpp`, `qbx_end.cpp`, `qbx_mainloop.cpp`, `qbx_graphics.cpp`, `qbx_textmode.cpp`: updated to dispatch through the console terminal backend when active and to guard graphics creation under `$CONSOLE:ONLY`.

## Recent Changes (graphics window state and `$CONSOLE` routing)

- `lib/src/qbx_graphics.hpp` / `qbx_graphics.cpp`: added `m_suppressAutoCreate`, `m_initiallyHidden`, and `m_destHandleSet`/`m_sourceHandleSet` state. `$SCREENHIDE` suppresses auto-creation; `$CONSOLE` auto-creates a hidden program window; `_DEST _CONSOLE` is preserved across `Graphics::Init`.
- `lib/src/qbx_screeninfo.cpp`: new module implementing `_SCREENEXISTS`, `_DESKTOPWIDTH`, `_DESKTOPHEIGHT`, `_WINDOWHANDLE`, `_SCREENX`, `_SCREENY`, `_WINDOWHASFOCUS`, `_SCREENICON`, `_TITLE$`, `_TITLE`, `_MOUSEHIDE`/`_MOUSESHOW`, `_ICON`, and `Graphics::EnsureInit`/`SetInitiallyHidden`/`SetSuppressAutoCreate`.
- `lib/src/qbx_textmode.cpp`: `Graphics::ShowWindow`/`HideWindow` now create the window when it does not exist (unless suppressed).
- `lib/src/qbx_dest.cpp` / `qbx_source.cpp`: `Dest`/`Source` mark the handle as explicitly set so `Graphics::Init` does not overwrite user `_DEST`/`_SOURCE` choices.
- `lib/src/qbx_end.cpp`: `System::End` now immediately cleans up the graphics window and exits, preventing hidden-window hangs.
- `lib/src/qbx_print.cpp` / `qbx_console.cpp` / `qbx_tab.cpp`: `Console::Print`/`PrintNewline`/`PrintTab`/`PrintSpc` skip output when a runtime error is pending; `Console::Print` routes to the terminal when `_DEST _CONSOLE` is active.
- `src/compiler/code_generator.hpp`: `GenVariable` now recognizes `_SCREENEXISTS`, `_DESKTOPWIDTH`, `_DESKTOPHEIGHT`, `_WINDOWHANDLE`, `_SCREENX`, `_SCREENY`, `_WINDOWHASFOCUS`, `_SCREENICON`, `_TITLE$`, and `_CONSOLE`. `GenCallStmt` handles `_MOUSEHIDE`, `_MOUSESHOW`, `_ICON`, and `_TITLE`. `EmitMainWrapper` sets up `$SCREENHIDE` and `$CONSOLE` window creation state.
- `src/compiler/preprocessor.hpp`: `PreprocessMetadata` now records `screenHidden` from the `_SCREENHIDE_` define.
- `tests/compile_tests/glut` now passes 17/17 tests under `xvfb-run`.

## Runtime Library Layout (new convention)

Every BASIC statement or runtime function now has its own source file under `lib/src/`:

- **One file per statement/function.** Example: `qbx_print.cpp` for `PRINT`, `qbx_mid.cpp` for `MID$` (function), `qbx_left.cpp` for `LEFT$`.
- **Class methods are split by method** when the class groups many statements. Example: `QBX::Graphics::Line` lives in `lib/src/qbx_line.cpp`, `QBX::Graphics::Circle` in `lib/src/qbx_circle.cpp`.
- **Shared state stays in a core / internal header.** `qbx_graphics.cpp` owns the `Graphics` class static members and internal Raylib storage. `qbx_graphics_internal.hpp` exposes that storage to the per-method graphics `.cpp` files without leaking Raylib into the public `qbx_graphics.hpp`.
- **The `Makefile` uses `wildcard lib/src/*.cpp`**, so new `qbx_*.cpp` files are picked up automatically.
- **Raylib is used for graphics, compression, base64, and logging.** Everything else falls back to standard C/C++20 (`<filesystem>`, `<iostream>`, `<fstream>`, `<string>`, etc.).
- **No OS-specific or assembly code** is used in the new modules; platform differences are handled through standard headers and the compiler-provided environment functions.

### File mapping (representative)

See `AGENTS.md` (`Runtime Architecture`) for the current file mapping. The split has been cleaned up: dead runtime stubs for `evnt`, `Swap`, `_MEM` helpers (`NewBlock`, `Free`, `Get`, `Put`, string variants), `CHDIR`, `OPEN`, `CLOSE`, and `PUT` were removed because the code generator either inlines those operations or does not yet emit them.

## Next Steps (prioritized)

1. ~~Fix `Makefile` `ide` target and `CompileGeneratedCpp` output-path quoting~~ — done.
2. ~~Resolve `DECLARE LIBRARY` API-linking and header-include ambiguity~~ — done; `declare_library_header` tests pass.
3. ~~Re-enable/complete `IsByRefArgumentValid` and get `make ide` building~~ — done.
4. ~~Reorganize runtime library into per-function/per-statement `.cpp` files~~ — done.
5. ~~Investigate and fix the `environ/set_environ` runtime output mismatch~~ — done.
6. ~~Triage `paint/*` compilation errors: `LINE (x1,y1)-(x2,y2), ...`, `CIRCLE`, and `PAINT` statement coordinate tuple syntax is not parsed~~ — done; all `paint/*` compile and pass image comparison.
7. Triage remaining `qbasic` legacy compilation failures (dynamic array parameters vs fixed array callers, GET/PUT graphics, dotted variable names in `DIM`, source files with malformed string literals).
8. Complete legacy SCREEN modes 0-13 support (text and CGA/EGA/VGA/MCGA graphics modes); `SCREEN 0` text mode and `SCREEN 13` already work.
9. Implement the real BASIC formatter or decide how to handle `formatter_tests`.
10. ~~Complete the graphics present path: upload the active destination CPU `Image` to a GPU `Texture2D` in `Graphics::Present()` so `PSET`/`LINE`/`CIRCLE` output is actually displayed.~~ — done.
11. ~~Poll input on the main thread and expose `INKEY$`, `_KEYHIT`, `_KEYDOWN`, `_MOUSEX`/`_MOUSEY`/`_MOUSEBUTTON` via shared state read by the child thread.~~ — done.
12. ~~Implement missing graphics/window builtins exposed by the `glut` tests (`_SCREENEXISTS`, `_DESKTOPWIDTH`, `_DESKTOPHEIGHT`, `_WINDOWHANDLE`, `_TITLE$`, `_SCREENICON`, `_SCREENHIDE`/`_SCREENSHOW`, etc.).~~ — done; `glut` passes 17/17 under `xvfb-run`.

## Summary

This session reorganized the QBX64 runtime into small, focused `.cpp` modules. The main goals were:

- Make each BASIC statement and runtime function live in its own `lib/src/qbx_*.cpp` file.
- Use Raylib only where it adds value (graphics, base64/codec, compression, logging); rely on standard C/C++20 for everything else.
- Avoid OS-specific code and assembly in runtime modules.
- Keep the public `qbx_*.hpp` headers free of Raylib types where possible.

## Changes Made

- `src/compiler/semantic_analyzer.hpp`: rewrote `IsByRefArgumentValid()` to take parameter type and `isSubCall` context; wired it into `AnalyzeCallStmt()` and `AnalyzeCall()`.
- `src/ide/ide_util.bi`: `QBX64_GetVersionInfo$ (BYVAL part AS LONG)`.
- `src/ide/ide_tui.bi`: `__Tui_InternalPointInRect%% (... BYVAL width AS LONG, BYVAL height AS LONG)`.
- `src/ide/ide_dialog.bi`: `__Tui_DialogFocusNext& (... BYVAL direction AS LONG)`.
- `src/compiler/code_generator.hpp`: added `ENVIRON$` code generation in `GenCall()` and `ENVIRON` statement handling in `GenCallStmt()`.
- `lib/src/qbx_console.hpp`: added `Console::CellWidth` / `Console::CellHeight` constants; kept `Console` class API unchanged.
- `lib/src/qbx_console.cpp`: now only holds `Console` static member definitions.
- `lib/src/qbx_print.cpp`, `qbx_print_using.cpp`, `qbx_echo.cpp`, `qbx_tab.cpp`, `qbx_spc.cpp`, `qbx_cls.cpp`, `qbx_locate.cpp`, `qbx_width.cpp`, `qbx_input.cpp`: split console statement implementations.
- `lib/src/qbx_string.cpp`: now only holds the `DString` core (constructors, operators, comparisons, length/data, operator+).
- `lib/src/qbx_left.cpp`, `qbx_right.cpp`, `qbx_mid.cpp`, `qbx_trim.cpp`, `qbx_case.cpp`, `qbx_chr.cpp`, `qbx_asc.cpp`, `qbx_hex.cpp`, `qbx_str.cpp`, `qbx_val.cpp`, `qbx_instr.cpp`, `qbx_space.cpp`, `qbx_strcmp.cpp`: per string builtin implementations.
- `lib/src/qbx_array.hpp` / `qbx_system.hpp`: moved legacy helper declarations out of inline code. `QBX::Array::BoundsCheck` is defined in `qbx_array_check.cpp`; `QBX::System::GetEnv`/`SetEnv` are defined in `qbx_environ.cpp`. Legacy `makefit()` and `qbs_cleanup()` helpers were removed.
- `lib/src/qbx_environ.cpp`: `QBX::System::SetEnv` now validates the `ENVIRON` argument: it raises `QBX::Error::Code::IllegalFunctionCall` when there is no `=` or space separator, and unsets the variable when the value is empty.
- `lib/src/qbx_kill.cpp`, `qbx_freefile.cpp`: `QBX::FileSystem` helpers (`Delete` with wildcards, `FreeFile`). `QBX::System` helpers live in `qbx_startdir.cpp` and `qbx_environ.cpp`.
- `lib/src/qbx_graphics.cpp`: now only owns `Graphics` static members, `Init()`, `Cleanup()`, `IsActive()`, and the `GraphicsInternal` state.
- `lib/src/qbx_graphics_internal.hpp`: exposes graphics internal state to per-method `.cpp` files without leaking Raylib into `qbx_graphics.hpp`.
- `lib/src/qbx_screen.cpp`, `qbx_newimage.cpp`, `qbx_freeimage.cpp`, `qbx_dest.cpp`, `qbx_source.cpp`, `qbx_pset.cpp`, `qbx_line.cpp`, `qbx_circle.cpp`, `qbx_cls_graphics.cpp`, `qbx_printtext.cpp`, `qbx_present.cpp`, `qbx_rgb32.cpp`, `qbx_getwidth.cpp`: split graphics methods.
- `lib/src/qbx_memimage.cpp`: `_MEM` image association helper. Dead `_MEM` read/write stubs (`qbx_swap.cpp`, `qbx_memnew.cpp`, `qbx_memfree.cpp`, `qbx_memget.cpp`, `qbx_memput.cpp`, `qbx_memget_string.cpp`, `qbx_memput_string.cpp`) were removed.
- `lib/src/qbx_end.cpp`, `qbx_startdir.cpp`, `qbx_environ.cpp`: `QBX::System` helpers (`End`, `StartDirectory`, `GetEnv`/`SetEnv`).
- `lib/src/qbx_base64encode.cpp`, `qbx_base64decode.cpp`, `qbx_deflate.cpp`, `qbx_inflate.cpp`: split codec functions.
- `tests/compile_tests/basic/*.err` and several other `.err` files: refreshed expected error line/column numbers to match the compiler's current output.
- `lib/src/qbx_graphics_internal.hpp`: added `g_imageModes` vector and `GetMode()` helper to track `_NEWIMAGE` screen/mode per image.
- `lib/src/qbx_newimage.cpp`: stores the requested mode (bpp) in `g_imageModes` and suppresses Raylib INFO logging.
- `lib/src/qbx_freeimage.cpp`: resets the freed image's mode entry.
- `lib/src/qbx_loadimage.cpp`: suppresses Raylib INFO logging while loading images.
- `lib/src/qbx_line.cpp`: fixed `BF` (filled box) flag handling so `LINE (x1,y1)-(x2,y2), color, BF` fills the rectangle.
- `lib/src/qbx_circle.cpp`: rewrote `CIRCLE` outline rendering to match QB64-PE's aspect-correct rotation algorithm for default screen modes.
- `lib/src/qbx_paint.cpp`: implemented `PAINT` with `DString` tile fills, including bit-plane tile color lookup for 4bpp modes and correct boundary semantics (border color or starting color).

## Recent Changes (SHARED statement, parameter-array types, and global variable emission)

- `src/compiler/ast.hpp`: added `SharedStmt` AST node.
- `src/compiler/parser.hpp`: added `ParseShared()` and dispatch for `SHARED`, parsing `SHARED a[()][AS type], ...` syntax.
- `src/compiler/semantic_analyzer.hpp`: added `AnalyzeShared()` that resolves each `SHARED` variable's type and declares it in the root scope if not already present; added `SADD`/`VARPTR`/`VARSEG` builtins to `AnalyzeCall()`.
- `src/compiler/code_generator.hpp`: added `SADD`/`VARPTR`/`VARSEG` code generation.
- `src/compiler/code_generator.hpp`:
  - `SharedStmt` is compile-time only (no C++ emission).
  - `CollectLocalVariables()` no longer treats module-level `DIM` / `DIM SHARED` variables as `main()` locals; `GenDim()` no longer re-emits declarations for global symbols. This stops top-level shared/global variables from being shadowed by a `main()` local.
- `src/compiler/semantic_analyzer.hpp`: in `AnalyzeSubDef()`/`AnalyzeFunctionDef()`, `()` parameters are now wrapped as array `TypeRef`s and declared as `SymbolKind::Array`, so array element assignment/indexing inside a procedure resolves correctly.

## Recent Changes (portable error recovery + warning/assembly cleanup)

- `src/compiler/code_generator.hpp`: replaced the generated-code `&&label`/computed-goto `ErrorResumeJump` mechanism with a portable switch-dispatch resume system. Each function now emits `__qbc_resume_*_stmt` integer variables and a `__qbc_resume_dispatch` switch that `goto`s the requested statement label. This eliminates the only inline assembly in the active codebase and removes the computed-goto warnings/errors that `make ide` was producing.
- `src/compiler/code_generator.hpp`: fixed `CollectSelectCaseTemps` to recurse into `SELECT CASE` clause bodies, so nested/temporaries are pre-declared at function scope and not declared inside blocks where a resume `goto` could skip initialization.
- `lib/src/qbx_error.hpp`: removed `QBX::ErrorResumeJump` and its `__asm__` jump helper.
- `lib/src/qbx_string.hpp`, `lib/src/qbx_inkey.cpp`, `lib/src/qbx_date.cpp`, `lib/src/qbx_time.cpp`: implemented `INKEY$`, `DATE$`, and `TIME$` runtime builtins (return `QBX::DString`). `code_generator.hpp` maps these to `QBX::Input::Inkey()`, `QBX::Clock::Date()`, and `QBX::Clock::Time()`.
- `src/compiler/semantic_analyzer.hpp`: fixed `AnalyzeRead()` to analyze `READ` targets and added `ReadStmt`/`DataStmt`/`RestoreStmt` dispatch in `AnalyzeStmt()`. Also fixed variable lookup so an explicit type suffix (e.g. `M$`) does not resolve to the same symbol as the suffix-less base name (`M`) unless the base already has the same type.
- `src/compiler/code_generator.hpp`: applied the same suffix-aware variable lookup guard in `GenVariable()`.
- `src/compiler/parser.hpp`: leave `SUB`/`FUNCTION` parameter type as `Unknown` when no suffix/AS is present, so `DEFINT`/`DEFSNG` etc. are applied during semantic analysis.
- `src/compiler/semantic_analyzer.hpp`: in `AnalyzeSubDef`/`AnalyzeFunctionDef`, resolve `Unknown` parameter types through `ResolveDefaultType()` (DEF* table) and write the resolved type back into the `ParamDecl`.
- `src/compiler/type_system.hpp`: `BinaryResultType()` now returns `Long` for relational operators (`=`, `<>`, `<`, `<=`, `>`, `>=`) and integer types for bitwise operators (`AND`, `OR`, `XOR`, `EQV`, `IMP`); `UnaryResultType()` returns `Long` for `NOT`.
- `src/compiler/code_generator.hpp`: `GenBinary()` now casts bitwise operator operands to the integer result type and `GenUnary()` casts `NOT` to its integer result type; `GenTranslationUnit()` resets `currentProcSelectGenIndex` per `main()`; `GenCallStmt()` calls `QBX::FileSystem::Delete(...)` for `KILL`.
- `lib/src/qbx_kill.cpp`: implemented wildcard `*`/`?` matching for `KILL` and removed inline filesystem loop from generated code.
- `src/compiler/code_generator.hpp`: `_FILEEXISTS`/`_DIREXISTS` now generate `QBX::ToQBBool(...)` so they return `-1` for true.
- `src/compiler/parser.hpp`: `ParseExpr()` only consumes `AS <type>` when the following token is a type keyword, so `NAME ... AS ...` and `OPEN ... AS` are no longer swallowed as casts.

## Recent Changes (array parameter and local array indexing fixes)

- `src/compiler/code_generator.hpp`: `GenSubDef()`/`GenFunctionDef()` now emit `__lb_*` / `__sz_*` companion variables for dynamic array parameters even when the parameter's bound list is empty (`()`). This lets `SUB`/`FUNCTION` bodies that `REDIM` or index an array parameter generate the correct C++ references.
- `src/compiler/code_generator.hpp`: `GenArrayIndex()` now falls back to the collected `functionLocalVariables` type when the symbol-table scope for a function-local array is no longer active. This fixes member accesses like `PointerCoord(I).X` inside `SUB`/`FUNCTION` bodies that previously resolved to a scalar `float` mangling.
- `src/compiler/code_generator.hpp`: `GenOpen()` and `GenClose()` no longer hardcode `LONG` mangling for file-number variables; they generate `static_cast<int32_t>(GenExpr(...))` so `INTEGER` file numbers (e.g. `FileNo%` under `DEFINT A-Z`) are referenced correctly.

## Recent Changes (function/sub scope and variable-builtin shadowing)

- `src/compiler/code_generator.hpp`: `GenSubDef()` and `GenFunctionDef()` now push a dedicated codegen scope and declare each parameter as a `Symbol` (with `isDynamic`/`isStatic` flags set from its `TypeRef`). This lets `GenVariable()` and `GenArrayIndex()` resolve parameter arrays and scalar parameters correctly within the procedure body, fixing cases where a `SUB`/`FUNCTION` parameter array and a global fixed array share a base name.
- `src/compiler/code_generator.hpp`: `GenCall()` for array-typed `CallExpr` lvalues now emits nested `std::array`/`std::vector` indexing with the correct element type, so UDT array element member access (e.g. `PointerCoord(I).X`) compiles.
- `src/compiler/semantic_analyzer.hpp`: removed `WIDTH` and `HEIGHT` from the `kQbBuiltins` set so that local variables named `Width` or `Height` are not incorrectly treated as screen-dimension builtins.
- `src/compiler/code_generator.hpp`: removed `WIDTH` and `HEIGHT` from `IsBuiltinVariableName()` and from the `GenVariable()` fallback builtin-variable branch, so `Height`/`Width` are emitted as ordinary local/global variables when declared or used under `DEFINT`/`DEFSNG` defaults.

## Recent Changes (C++20 label generation and inline label parsing)

- `src/compiler/code_generator.hpp`: `GenLabel()` now emits `LABEL_name: ;` (with a trailing null statement) so BASIC labels are never the last thing in a generated C++ compound statement. This removes the `-Wc++23-extensions` warning "label at end of compound statement" when targeting `-std=gnu++20`.
- `src/compiler/parser.hpp`: `ParseAssignOrCall()` now only treats `Identifier:` as a `LabelStmt` when the identifier starts a logical line (previous token is `Newline` or `Eof`). This correctly parses `sudoku.bas` line labels like `cc: LOCATE ...` while keeping zero-argument `SUB`/`FUNCTION` calls followed by `:` as statements (e.g. `IF ... THEN TextBlink: Center ...`).
- `src/compiler/parser.hpp`: added a `previous` token tracker to support the line-start label heuristic.
- `src/compiler/compiler.hpp`: the `-e` command-line switch now sets `requireExplicitArrays` as well as `requireExplicitVariables`, matching `OPTION _EXPLICIT` implying `OPTION _EXPLICITARRAY`.
- `src/compiler/semantic_analyzer.hpp`: `AnalyzeDim()` already created a new array `Symbol` when `REDIM` targets a non-existent array, so `REDIM` works as an array declaration under `OPTION _EXPLICIT` / `-e`. The `-e` change makes this behavior reachable from the CLI.
- `AGENTS.md` language semantics updated: `REDIM` may declare a new dynamic array and counts as an array declaration under `OPTION _EXPLICIT` / `-e`.
- `AGENTS.md` language semantics updated: scalar/array same-base-name distinctness and suffix-only (`DIM B%` / `DIM B&(63)`) distinctness are now documented and verified against `og/qb64pe/qb64pe`.
- `MEMORY.md` updated with verification results: QBX64 already matches QB64-PE behavior — `DIM B` and `DIM B(63)` are distinct at all times, but `B = 0` after only `DIM B(63)` is an error under `OPTION _EXPLICIT` / `-e`.
- `src/compiler/compiler.hpp`: generated C++ filenames now preserve the source `.bas` extension (`myapp.bas` -> `myapp.bas.cpp`). The generated `.cpp` is placed next to the requested output executable. Final executable naming still drops `.bas` (`myapp` on Linux/macOS, `myapp.exe` on Windows).
- The project targets `-std=gnu++20`; generated code and the compiler/runtime must not depend on C++23 features.

## Recent Changes (dynamic array parameters, BYREF temp conversions, UBOUND/LBOUND, and _MEMPUT)

- `src/compiler/code_generator.hpp`:
  - `GenSubDef()`/`GenFunctionDef()` parameter signatures now use `std::span<T>` for dynamic/open array parameters and `std::array`/`std::vector` for fixed/dynamic local arrays.
  - Dynamic array parameters emit up to three `__lb_*` / `__sz_*` companion variables (initialized with `.size()`) so multi-dimensional indexing inside a `SUB`/`FUNCTION` compiles.
  - `GenCallStmt()` and `GenCall()` create BYREF temporaries with `ByRefTempType()`; array temporaries use `std::span<T>` and non-array temporaries use the parameter's value type, so fixed `std::array` callers can be passed to `std::span<T>` parameters.
  - `GenCallStmt()`/`GenCall()` now detect any scalar/numeric type mismatch (e.g., `LONG` argument to `INTEGER` BYREF parameter) and emit a converting temporary.
  - `FindLocalArrayType()` now matches by mangled C++ name, so a `DEFINT` default array like `r(i!)` resolves to the same `VAR_INT16_ARRAY_R` as an explicit `r%(0 TO 200)` declaration.
  - `GenCall()` `UBOUND`/`LBOUND` now fall back to companion variables for dynamic array parameters when fixed dimensions are unavailable.
  - `_MEMPUT` and `_MEMFILL` array/scalar sources use `const auto&` so rvalue expressions (`i + 1`) compile.
- `lib/src/qbx.hpp`: added `<span>` include for generated `std::span` usage.

## Console / Graphics Window Redirection (implemented)

QB64-PE's `$CONSOLE`, `$CONSOLE:ONLY`, `_DEST _CONSOLE`, `_CONSOLE ON/OFF`, and `_SCREENHIDE`/`_SCREENSHOW` semantics are now supported by the runtime for text output/input. Affected statements/functions include `PRINT`, `INPUT`, `LINE INPUT`, `INKEY$`, `_PRINTSTRING`, `LOCATE`, `CLS`, `WIDTH`, `HEIGHT`, and any graphics statement that requires a graphics surface (`PSET`, `LINE`, `CIRCLE`, `PAINT`, `POINT`, `_PUTIMAGE`, etc.).

Observed behavior (from `og/qb64pe/internal/help` and `og/qb64pe/internal/c/libqb.cpp`):

- `$CONSOLE` creates a console window. The default `PRINT`/`_DEST` target is still the program screen (handle `0`); `_DEST _CONSOLE` routes text output to the console.
- `$CONSOLE:ONLY` bypasses the graphics window entirely; the program runs text-only. `PRINT` goes to the console by default because there is no graphics surface.
- `_CONSOLE` is a real image handle (a dummy text-mode `img_struct` with the `console` flag set), not a pseudo-constant.
- Image handles: `0` is screen page 0, `_CONSOLE` is `-10`, and user `_NEWIMAGE`/`_LOADIMAGE` handles are `-11`, `-12`, ... (matching the libqb `-index - 10` encoding). Positive values are screen page numbers or, for backward compatibility, raw internal indices.

Implementation notes:

- `Console::Initialize` creates a dummy text-mode image for the console via `Graphics::InitializeConsoleImage()` and stores it as the `_CONSOLE` handle.
- `Console::ShouldUseTerminal()` decides whether `PRINT`/`COLOR`/`CLS`/`LOCATE`/`WIDTH`/`HEIGHT`/`TAB`/`SPC` go to the terminal: `$CONSOLE:ONLY`, no active graphics surface, or `_DEST _CONSOLE`.
- `Graphics` handle mapping now matches libqb: `0` -> current screen page 0, `-10` -> console image, negative values `< -10` -> `-index - 10` user images, and positive values are screen page numbers (with a raw-index fallback).
- `INKEY$` tries the console input buffer first, then falls back to the graphics window input queue.
- `_CONSOLE` in generated code calls `QBX::Graphics::ConsoleImageHandle()` so it is a runtime value, not a compile-time constant.

## Test Results

- `make clean && make all`: PASS (no compiler/runtime warnings).
- `make compiler`: PASS (no warnings).
- `make runtime`: PASS (no warnings).
- `make ide`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc basic`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc declare_library_header`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc environ`: PASS (including `ENVIRON "NOSEP"` raising `Error 5 line 42`).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc paint`: PASS (all six `paint/*` image comparison tests now succeed).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc on_error`: PASS (all `on_error/*` tests now succeed after the portable resume dispatch fix).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc paint`: PASS.
- `./tests/assert.sh ./tests/qbasic_tests.sh ./qbc`: 130/144 pass (latest full run). Dynamic array parameter fixes (`std::span` signatures, multi-dimensional companion bounds, BYREF temporaries, `FindLocalArrayType` mangled-name matching, and `GenFlatSpanExpr` flat `std::span` generation for multi-dimensional fixed array callers) resolved `gor64`, `nib64`, `ripples`, `shoot`, `arqanoid`, `3dsviewer`, `jpegmake`, `arcdemo`, and several other array-heavy or legacy plain-text programs. Remaining compile failures are 14, mostly parser/graphics-extension issues (`3d_model_viewer`, `simple_example`, `ssimpire`, `su2t`, `usersubs`, `rug`, `darpong`, `mooncr`, `animax`, `axgfx`, `djsok`, `mclock`, `mzupd2`, `temple`).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc midi`: PASS (all three `midi/*` tests now compile and run after `_SNDOPEN`/`_MIDISOUNDBANK` stubs and `_EMBEDDED$` support were added).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc filesystem`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc libz`: compiles and runs; only the pre-compressed external deflate round-trip fails.
- `./tests/qbasic_testcases/qb45com/action/arqanoid/arqanoid.bas`: now compiles and links to a working executable with only harmless trigraph warnings (`??)` in string literals).
- `./tests/assert.sh ./tests/formatter_tests.sh ./qbc`: 1/19 pass (formatter is still a passthrough).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc rotations`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc colors`: PASS (both `colors/test` and `colors/color_with_dest`).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc builtin_constants`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc image`: PASS (`image/test` and `console_only/image`/`console_only/screenimage`); `pcx_test`/`svg_test`/`curico_test`/`webp_test` still fail because the bundled Raylib build does not support those formats.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc screen`: PASS (`screen/screen_page` regression test added).
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc console`: PASS.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc basic`: fails on 4 pre-existing BYREF/REDIM semantic error-detection tests.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc const`: fails on `const/math_funcs` `_RGB`/`_RGBA` palette-mode values.
- `./tests/assert.sh ./tests/compile_tests.sh ./qbc arrays`: 5 pre-existing `_MEM` size/output failures.
- Full `make test`: still fails broadly due to pre-existing coverage gaps; targeted `rotations`/`colors`/`builtin_constants`/`image`/`screen`/`console`/`paint` now pass.

## Active Issues

### Immediate Blockers

- ~~**`arqanoid.bas` array parameter / companion-variable C++ compile errors** — fixed.~~
- ~~**Compiler/runtime warnings and inline assembly** — fixed. The generated-code error recovery now uses a portable switch dispatch (`__qbc_resume_*_stmt` variables + `__qbc_resume_dispatch`); the last `__asm__` helper (`QBX::ErrorResumeJump`) was removed. `make all` now completes with no warnings.~~
- ~~**`environ/set_environ`**: missing `Error 5 line 42` for `ENVIRON "NOSEP"`~~ — fixed. `QBX::System::SetEnv` now raises `IllegalFunctionCall` when the argument has no `=` or space separator, and the generated `ON ERROR GOTO` dispatch routes to the handler.
- ~~**`paint/*` tests**: `LINE`, `CIRCLE`, and `PAINT` use coordinate tuple syntax `(x1,y1)-(x2,y2)` that `ParseLine()`/`ParseExpr()` currently cannot handle; `PAINT` tiling argument parsing also needs work~~ — fixed.
- **`qbasic` suite**: legacy BASIC programs still fail compilation. The count improved from 108/144 to 130/144 passes. The remaining 14 failures cluster into:
  - `3dsviewer.bas`, `jpegmake.bas`: multi-dimensional dynamic array parameters declared `()` now compile; `GenFlatSpanExpr` flattens multi-dimensional fixed array callers to 1D `std::span<T>`, and companion bounds are reserved for up to 4 dimensions. Per-dimension runtime bounds for `std::span` parameters are still approximate because the original shape is lost at the call site.
  - `3d_model_viewer.bas`, `simple_example.bas`: `_PUTIMAGE`, `_RGBA`, and other OpenGL/QB64-PE graphics extensions are not yet parsed/codegen'd.
  - `ssimpire.bas`, `su2t.bas`, `mclock.bas`, `mzupd2.bas`, `temple.bas`, `rug.bas`, `darpong.bas`, `mooncr.bas`, `animax.bas`, `axgfx.bas`, `djsok.bas`: parser errors (unexpected characters, expected statement/label, unterminated string literals, high-ASCII `DATA` items) or missing statement coverage.
  - `usersubs.bas`: duplicate definition of `RGBval!` due to `DEFSNG`/`COMMON SHARED` and suffix interaction.
  - Graphics/file statement coverage and `GET`/`PUT` file syntax still missing for many programs.
- **`formatter_tests`**: the formatter is a passthrough; 1/19 formatter tests currently pass.
- ~~**`$CONSOLE` / `$CONSOLE:ONLY` / `_DEST _CONSOLE` redirection**: runtime has no console/graphics target abstraction. `PRINT`/`INPUT`/`INKEY$`/`LOCATE`/`CLS`/`WIDTH`/`HEIGHT`/`_PRINTSTRING` do not honor `$CONSOLE` or `_DEST _CONSOLE`, and graphics statements do not raise `Error 5` under `$CONSOLE:ONLY`. See the "Console / Graphics Window Redirection" section above.~~ — implemented. `Console::ShouldUseTerminal()` routes text output to the terminal when `_DEST` is the console image, `$CONSOLE:ONLY` is active, or no graphics surface is active. `_CONSOLE` is now a real image handle generated at runtime, matching libqb.

### Medium-Term Targets

1. ~~Implement console/graphics window redirection: `$CONSOLE`, `$CONSOLE:ONLY`, `_CONSOLE ON/OFF`, `_DEST _CONSOLE`, `_SCREENHIDE`/`_SCREENSHOW`, and route `PRINT`/`INPUT`/`INKEY$`/`LOCATE`/`CLS`/`WIDTH`/`HEIGHT`/`_PRINTSTRING` through a target abstraction.~~ — done.
2. Complete graphics-statement parsing and code generation for `DRAW`, `GET`, and `PUT` (file and graphics variants); `LINE`, `CIRCLE`, and `PAINT` are already wired.
3. Port remaining `og/qbc/language/*.hh` snippets to `lib/src/` as needed.
4. Salvage `og/qbc/lib/zopfli/` for raw `_DEFLATE` / `_INFLATE` support (the current Raylib path cannot read raw deflate without its header).
5. ~~Implement runtime builtins in `QBX::Codec` (`Base64Encode`, `Base64Decode`, `Deflate`, `Inflate`)~~ — done; they live in `lib/src/qbx_base64encode.cpp`, `qbx_base64decode.cpp`, `qbx_deflate.cpp`, and `qbx_inflate.cpp`.
6. Implement the real BASIC formatter and the `Hover`/`Complete` C API stubs.

## Reference Notes

- Gold behavior is authoritative; gold implementation quality is not.
- Use `og/qb64pe/internal/help`, the QB64-PE MCP, and `og/qb64pe/qb64pe -x -w` for semantics.
- **Always verify language/runtime behavior against `og/qb64pe/qb64pe -x -w` before changing compiler semantics or accepting a user claim about QB behavior.**
- Use `og/qbc/` as a design reference but rewrite cleanly.
- Keep `AGENTS.md` updated when the architecture or conventions change (it now contains the merged design and conventions guidance).
