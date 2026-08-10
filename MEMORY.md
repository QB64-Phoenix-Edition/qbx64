# QBX64 Memory

Short-term context and actionable items for the QBX64 project.

Last updated: current session

## Current session — implement `[[$CHECKING]]` metacommand (completed)

- Added `$CHECKING`/`$CHECKING:ON`/`$CHECKING:OFF` to `PreprocessMetadata` as
  per-location `checkingChanges` with a default state of `ON`.
- Updated `ResetDefines` to set the `_CHECKING_` preprocessor flag to `1`.
- `CodeGenerator` now queries `PreprocessMetadata::CheckingAt(stmt.location)`
  and skips the per-statement `QBC_ERROR_CHECK(...)` when `$CHECKING:OFF` is
  active at that statement's source location.
- Added `(void)` casts to `QBC_RESUME_VARS()` to keep the resume variables from
  producing `-Wunused-variable` warnings when `$CHECKING:OFF` removes the error
  checks that use them.
- Added a dead `if (false) goto __qbc_resume_dispatch;` anchor after all
  function-level variable prologues so the `__qbc_resume_dispatch` label is
  always considered used without crossing any variable initializations.
- Added `tests/compile_tests/checking/` with four regression tests:
  - `checking_off.bas` — `$CHECKING:OFF` suppresses the `_ASSERT` abort.
  - `checking_off_print.bas` — `$CHECKING:OFF` does not break a normal `PRINT`.
  - `checking_on.bas` — default checking catches `_ASSERT` under `ON ERROR RESUME NEXT`.
  - `checking_toggle.bas` — `$CHECKING:OFF` then `$CHECKING:ON` toggles checking.
- Verified `make compiler`, `make runtime`, `make ide`, `make format-cpp`,
  `assert`, `on_error`, `precomp-flags`, and `checking` compile-test
  categories pass. `basic` shows only the pre-existing
  `array_static_redim_rejected` / `array_dim_static_redim_rejected` failures.
- Removed the `[[$CHECKING]]` line from `TODO.txt`.

## Active blockers / known pre-existing failures

- `make test` still fails broadly in the `qbasic` legacy suite and the `formatter` suite (formatter is a passthrough).
- `basic` compile-test category has pre-existing failures in `array_static_redim_rejected` / `array_dim_static_redim_rejected`.
- `_MEM` over fixed arrays with positive non-zero lower bounds reports `m.SIZE` as the storage size rather than the logical data size.
- `lib/external/` contains both `mongoose` and `cpp-httplib`; one should be chosen and the other removed when networking support is actively built.
- `og/` is read-only legacy reference; do not depend on it at build time.

## Next TODO item

- `[[$COLOR]]` (metacommand) — includes named color constants in a program.
