# QBX64 Memory

Short-term context and actionable items for the QBX64 project.

Last updated: current session

## Current session — implement `[[$ASSERTS]]` metacommand and `[[_ASSERT]]` statement (completed)

- Added `TokenKind::KwAssert` and wired `_ASSERT` as a first-class statement.
- Added `AssertStmt` AST node, parser, semantic analyzer, and code generator support.
- Updated preprocessor for `$ASSERTS` / `$ASSERTS:CONSOLE` and `PreprocessMetadata::assertsEnabled` / `assertsConsole`.
- Added `QBX::Error::Assert` runtime helper.
- Added `tests/compile_tests/assert/` regression tests.
- Verified `make compiler`, `make runtime`, and `make ide`, and the `assert`, `precomp-flags`, and `on_error` compile-test categories pass.
- Removed the `[[$ASSERTS]]` and `[[_ASSERT]]` lines from `TODO.txt`.

## Active blockers / known pre-existing failures

- `make test` still fails broadly in the `qbasic` legacy suite and the `formatter` suite (formatter is a passthrough).
- `basic` compile-test category has pre-existing failures in `array_static_redim_rejected` / `array_dim_static_redim_rejected`.
- `_MEM` over fixed arrays with positive non-zero lower bounds reports `m.SIZE` as the storage size rather than the logical data size.
- `lib/external/` contains both `mongoose` and `cpp-httplib`; one should be chosen and the other removed when networking support is actively built.
- `og/` is read-only legacy reference; do not depend on it at build time.

## Next TODO item

- `[[$CHECKING]]` (metacommand) — turns event and error checking OFF or ON.
